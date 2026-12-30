#include "max17260.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAX17260_DEFAULT_TIMEOUT_MS  100
#define MAX17260_POLL_INTERVAL_MS    10
#define MAX17260_POLL_MAX_STEPS      100  /* 1000 ms bounded timeout */
#define MAX17260_SOFTWAKEUP_EXIT     0x0090U
#define MAX17260_VERIFY_RETRIES      3
#define MAX17260_TASK_PERIOD_WAIT_MS 200  /* > 175.8 ms IC task period (Datasheet p.16) */

esp_err_t max17260_init(i2c_master_bus_handle_t bus, uint8_t addr_7bit, uint32_t scl_hz,
                        uint32_t rsense_mohm, max17260_handle_t *out_handle)
{
    if (bus == NULL || out_handle == NULL || scl_hz == 0U || rsense_mohm == 0U) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(out_handle, 0, sizeof(*out_handle));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr_7bit,
        .scl_speed_hz = scl_hz,
    };

    i2c_master_dev_handle_t dev = NULL;
    esp_err_t err = i2c_master_bus_add_device(bus, &dev_cfg, &dev);
    if (err != ESP_OK) {
        return err;
    }

    out_handle->dev = dev;
    out_handle->bus = bus;
    out_handle->addr = addr_7bit;
    out_handle->rsense_mohm = rsense_mohm;
    out_handle->timeout_ms = MAX17260_DEFAULT_TIMEOUT_MS;
    return ESP_OK;
}

esp_err_t max17260_deinit(max17260_handle_t *handle)
{
    if (handle == NULL || handle->dev == NULL) {
        return ESP_OK;
    }
    esp_err_t err = i2c_master_bus_rm_device(handle->dev);
    handle->dev = NULL;
    handle->bus = NULL;
    return err;
}

esp_err_t max17260_probe(const max17260_handle_t *handle)
{
    if (handle == NULL || handle->bus == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return i2c_master_probe(handle->bus, handle->addr, handle->timeout_ms);
}

esp_err_t max17260_read_reg16(const max17260_handle_t *handle, uint8_t reg, uint16_t *out_val)
{
    if (handle == NULL || handle->dev == NULL || out_val == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t rx[2] = {0};
    esp_err_t err = i2c_master_transmit_receive(handle->dev, &reg, 1, rx, sizeof(rx), handle->timeout_ms);
    if (err != ESP_OK) {
        return err;
    }

    *out_val = max17260_unpack_le16(rx);
    return ESP_OK;
}

esp_err_t max17260_write_reg16(const max17260_handle_t *handle, uint8_t reg, uint16_t val)
{
    if (handle == NULL || handle->dev == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[3];
    tx[0] = reg;
    max17260_pack_le16(val, &tx[1]);
    return i2c_master_transmit(handle->dev, tx, sizeof(tx), handle->timeout_ms);
}

static esp_err_t wait_bit_clear(const max17260_handle_t *handle, uint8_t reg, uint16_t mask)
{
    for (int step = 0; step < MAX17260_POLL_MAX_STEPS; ++step) {
        uint16_t val = 0;
        esp_err_t err = max17260_read_reg16(handle, reg, &val);
        if (err != ESP_OK) {
            return err;
        }
        if ((val & mask) == 0U) {
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(MAX17260_POLL_INTERVAL_MS));
    }
    return ESP_ERR_TIMEOUT;
}

/*
 * Clear Status.POR (bit 1) with read-back check on the POR bit only.
 * Checking full-word equality would spuriously fail because Status(0x00)
 * contains don't-care bits (D5/D4/D0) and asynchronous IC flags (dSOCi/Bst).
 */
static esp_err_t clear_status_por_and_verify(const max17260_handle_t *handle)
{
    for (int attempt = 0; attempt < MAX17260_VERIFY_RETRIES; ++attempt) {
        uint16_t cur = 0;
        esp_err_t err = max17260_read_reg16(handle, MAX17260_REG_STATUS, &cur);
        if (err != ESP_OK) {
            return err;
        }
        uint16_t cleared = (uint16_t)(cur & (uint16_t)(0xFFFFU ^ MAX17260_STATUS_POR_MASK));
        err = max17260_write_reg16(handle, MAX17260_REG_STATUS, cleared);
        if (err != ESP_OK) {
            return err;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
        uint16_t rb = 0;
        err = max17260_read_reg16(handle, MAX17260_REG_STATUS, &rb);
        if (err != ESP_OK) {
            return err;
        }
        if ((rb & MAX17260_STATUS_POR_MASK) == 0U) {
            return ESP_OK;
        }
    }
    return ESP_ERR_INVALID_RESPONSE;
}

static esp_err_t apply_temp_source_config(const max17260_handle_t *handle, bool use_external_ntc,
                                          bool *out_changed)
{
    if (out_changed != NULL) {
        *out_changed = false;
    }
    uint16_t cur_cfg = 0;
    esp_err_t err = max17260_read_reg16(handle, MAX17260_REG_CONFIG, &cur_cfg);
    if (err != ESP_OK) {
        return err;
    }
    uint16_t desired_cfg = max17260_config_select_temp_source(cur_cfg, use_external_ntc);
    if (desired_cfg != cur_cfg) {
        err = max17260_write_reg16(handle, MAX17260_REG_CONFIG, desired_cfg);
        if (err != ESP_OK) {
            return err;
        }
        if (out_changed != NULL) {
            *out_changed = true;
        }
    }
    return ESP_OK;
}

esp_err_t max17260_ez_setup(const max17260_handle_t *handle, const max17260_ez_config_t *cfg,
                            bool force, bool *out_ran_ez)
{
    if (handle == NULL || cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!max17260_ez_params_valid_for_rsense(cfg->design_cap_mah, cfg->ichg_term_ma,
                                             cfg->vempty_mv, cfg->vrecovery_mv,
                                             handle->rsense_mohm)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (out_ran_ez != NULL) {
        *out_ran_ez = false;
    }

    uint16_t status = 0;
    esp_err_t err = max17260_read_reg16(handle, MAX17260_REG_STATUS, &status);
    if (err != ESP_OK) {
        return err;
    }

    bool por = (status & MAX17260_STATUS_POR_MASK) != 0U;
    if (por || force) {
        /* 1. Wait for FStat.DNR == 0 before modifying EZ registers */
        err = wait_bit_clear(handle, MAX17260_REG_FSTAT, MAX17260_FSTAT_DNR_MASK);
        if (err != ESP_OK) {
            return err;
        }

        /* 2. Save HibCfg and exit hibernate mode per UG6595 */
        uint16_t saved_hibcfg = 0;
        err = max17260_read_reg16(handle, MAX17260_REG_HIBCFG, &saved_hibcfg);
        if (err != ESP_OK) {
            return err;
        }

        /* From this point on, route every error through hib_cleanup so SoftWakeup & HibCfg are restored */
        err = max17260_write_reg16(handle, MAX17260_REG_SOFTWAKEUP, MAX17260_SOFTWAKEUP_EXIT);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        err = max17260_write_reg16(handle, MAX17260_REG_HIBCFG, 0x0000U);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        err = max17260_write_reg16(handle, MAX17260_REG_SOFTWAKEUP, 0x0000U);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }

        /* 3. Configure external NTC1 source before ModelCfg refresh so model uses real NTC1 temp */
        err = apply_temp_source_config(handle, cfg->use_external_ntc, NULL);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }

        /* 4. Program EZ parameters (DesignCap, IChgTerm, VEmpty) */
        uint16_t design_cap_raw = max17260_mah_to_cap_raw(cfg->design_cap_mah, handle->rsense_mohm);
        uint16_t ichg_raw = max17260_ma_to_curr_raw((int32_t)cfg->ichg_term_ma, handle->rsense_mohm);
        uint16_t vempty_raw = max17260_encode_vempty(cfg->vempty_mv, cfg->vrecovery_mv);

        err = max17260_write_reg16(handle, MAX17260_REG_DESIGNCAP, design_cap_raw);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        err = max17260_write_reg16(handle, MAX17260_REG_ICHGTERM, ichg_raw);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        err = max17260_write_reg16(handle, MAX17260_REG_VEMPTY, vempty_raw);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }

        /* 5. Read-modify-write ModelCfg preserving auto-detected CSEL bit, then wait Refresh=0 */
        uint16_t existing_model_cfg = 0;
        err = max17260_read_reg16(handle, MAX17260_REG_MODELCFG, &existing_model_cfg);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        uint16_t next_model_cfg = max17260_build_model_cfg(
            existing_model_cfg, cfg->r100_ntc, cfg->vchg_high, cfg->model_id);
        err = max17260_write_reg16(handle, MAX17260_REG_MODELCFG, next_model_cfg);
        if (err != ESP_OK) {
            goto hib_cleanup;
        }
        err = wait_bit_clear(handle, MAX17260_REG_MODELCFG, MAX17260_MODELCFG_REFRESH);

hib_cleanup:
        {
            esp_err_t wake_clr_err = max17260_write_reg16(handle, MAX17260_REG_SOFTWAKEUP, 0x0000U);
            esp_err_t restore_err = max17260_write_reg16(handle, MAX17260_REG_HIBCFG, saved_hibcfg);
            if (err != ESP_OK) {
                return err;
            }
            if (wake_clr_err != ESP_OK) {
                return wake_clr_err;
            }
            if (restore_err != ESP_OK) {
                return restore_err;
            }
        }

        /* 6. Clear Status.POR and verify POR bit == 0 per UG6595 Section 3.4 */
        err = clear_status_por_and_verify(handle);
        if (err != ESP_OK) {
            return err;
        }

        if (out_ran_ez != NULL) {
            *out_ran_ez = true;
        }
        return ESP_OK;
    }

    /* Not running full EZ reload: still ensure temperature source matches board config */
    bool cfg_changed = false;
    err = apply_temp_source_config(handle, cfg->use_external_ntc, &cfg_changed);
    if (err != ESP_OK) {
        return err;
    }
    if (cfg_changed) {
        vTaskDelay(pdMS_TO_TICKS(MAX17260_TASK_PERIOD_WAIT_MS));
    }
    return ESP_OK;
}

esp_err_t max17260_read_telemetry(const max17260_handle_t *handle, max17260_telemetry_t *out)
{
    if (handle == NULL || out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(out, 0, sizeof(*out));

    uint16_t raw_vcell = 0, raw_avg_vcell = 0;
    uint16_t raw_curr = 0, raw_avg_curr = 0, raw_pwr = 0;
    uint16_t raw_soc = 0, raw_rep_cap = 0, raw_full_cap = 0;
    uint16_t raw_temp = 0, raw_die_temp = 0;
    uint16_t raw_tte = 0, raw_ttf = 0;

    esp_err_t err = max17260_read_reg16(handle, MAX17260_REG_DEVNAME, &out->dev_name);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_STATUS, &out->status);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_CONFIG, &out->config);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_MODELCFG, &out->model_cfg);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_VCELL, &raw_vcell);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_AVGVCELL, &raw_avg_vcell);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_CURRENT, &raw_curr);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_AVGCURRENT, &raw_avg_curr);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_POWER, &raw_pwr);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_REPSOC, &raw_soc);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_REPCAP, &raw_rep_cap);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_FULLCAPREP, &raw_full_cap);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_TEMP, &raw_temp);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_DIETEMP, &raw_die_temp);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_TTE, &raw_tte);
    if (err != ESP_OK) return err;
    err = max17260_read_reg16(handle, MAX17260_REG_TTF, &raw_ttf);
    if (err != ESP_OK) return err;

    out->vcell_mv = max17260_raw_to_mv(raw_vcell);
    out->avg_vcell_mv = max17260_raw_to_mv(raw_avg_vcell);
    out->current_ma = max17260_raw_to_ma(raw_curr, handle->rsense_mohm);
    out->avg_current_ma = max17260_raw_to_ma(raw_avg_curr, handle->rsense_mohm);
    out->power_mw = max17260_raw_to_mw(raw_pwr, handle->rsense_mohm);
    out->rep_soc_x100 = max17260_raw_to_soc_x100(raw_soc);
    out->rep_cap_mah = max17260_raw_to_mah(raw_rep_cap, handle->rsense_mohm);
    out->full_cap_mah = max17260_raw_to_mah(raw_full_cap, handle->rsense_mohm);
    out->temp_mc = max17260_raw_to_temp_mc(raw_temp);
    out->die_temp_mc = max17260_raw_to_temp_mc(raw_die_temp);
    out->tte_sec = max17260_raw_to_seconds(raw_tte);
    out->ttf_sec = max17260_raw_to_seconds(raw_ttf);
    out->por_flag = (out->status & MAX17260_STATUS_POR_MASK) != 0U;
    out->high_side_csel = (out->model_cfg & MAX17260_MODELCFG_CSEL_MASK) != 0U;
    return ESP_OK;
}
