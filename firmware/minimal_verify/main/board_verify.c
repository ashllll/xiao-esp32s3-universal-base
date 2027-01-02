#include "board_verify.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base_v14_1_pins.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_attr.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "base_verify";

static volatile board_led_mode_t s_led_mode = LED_MODE_HEARTBEAT_OK;

static void led_write(bool on)
{
    int level = on ? BASE_USER_LED_ACTIVE_LEVEL : (1 - BASE_USER_LED_ACTIVE_LEVEL);
    gpio_set_level((gpio_num_t)BASE_PIN_USER_LED, level);
}

static void led_task(void *arg)
{
    (void)arg;
    while (true) {
        board_led_mode_t mode = s_led_mode;
        switch (mode) {
            case LED_MODE_OFF:
                led_write(false);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LED_MODE_ON:
                led_write(true);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
            case LED_MODE_HEARTBEAT_OK:
                led_write(true);
                vTaskDelay(pdMS_TO_TICKS(80));
                led_write(false);
                vTaskDelay(pdMS_TO_TICKS(920));
                break;
            case LED_MODE_HEARTBEAT_WARN:
                led_write(true);
                vTaskDelay(pdMS_TO_TICKS(100));
                led_write(false);
                vTaskDelay(pdMS_TO_TICKS(120));
                led_write(true);
                vTaskDelay(pdMS_TO_TICKS(100));
                led_write(false);
                vTaskDelay(pdMS_TO_TICKS(680));
                break;
            case LED_MODE_HEARTBEAT_FAIL:
                led_write(true);
                vTaskDelay(pdMS_TO_TICKS(100));
                led_write(false);
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
        }
    }
}

void board_led_init_task(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << BASE_PIN_USER_LED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "USER_LED GPIO%d init failed: %s", BASE_PIN_USER_LED, esp_err_to_name(err));
        return;
    }
    led_write(false);
    if (xTaskCreate(led_task, "user_led", 2048, NULL, 1, NULL) != pdPASS) {
        ESP_LOGW(TAG, "USER_LED heartbeat task creation failed");
    }
}

void board_led_set_mode(board_led_mode_t mode)
{
    s_led_mode = mode;
}

static const char *reset_reason_str(esp_reset_reason_t reason)
{
    switch (reason) {
        case ESP_RST_POWERON:   return "POWERON";
        case ESP_RST_EXT:       return "EXT_PIN";
        case ESP_RST_SW:        return "SW_RESET";
        case ESP_RST_PANIC:     return "PANIC";
        case ESP_RST_INT_WDT:   return "INT_WDT";
        case ESP_RST_TASK_WDT:  return "TASK_WDT";
        case ESP_RST_WDT:       return "OTHER_WDT";
        case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
        case ESP_RST_BROWNOUT:  return "BROWNOUT";
        case ESP_RST_USB:       return "USB_SERIAL_JTAG";
        case ESP_RST_JTAG:      return "JTAG";
        default:                return "UNKNOWN";
    }
}

static const char *thermal_level_str(tmp102_thermal_level_t level)
{
    switch (level) {
        case TMP102_THERMAL_OK:   return "OK";
        case TMP102_THERMAL_WARN: return "WARN(>=75C)";
        case TMP102_THERMAL_CRIT: return "CRIT(>=85C X5R LIMIT!)";
        default:                  return "UNKNOWN";
    }
}

static const char *vbat_band_str(max17260_vbat_band_t band)
{
    switch (band) {
        case MAX17260_VBAT_UNDERVOLT:      return "UNDERVOLT(<2.50V)";
        case MAX17260_VBAT_LOW_TRANSITION: return "LOW_TRANSITION(2.50-3.00V)";
        case MAX17260_VBAT_NORMAL:         return "NORMAL(3.00-4.275V)";
        case MAX17260_VBAT_HIGH_WARN:      return "HIGH_WARN(4.275-4.35V)";
        case MAX17260_VBAT_OVERVOLT_CRIT:  return "OVERVOLT_CRIT(>4.35V!)";
        default:                           return "UNKNOWN";
    }
}

static void format_mc(int32_t mc, char *buf, size_t len)
{
    const char *sign = (mc < 0) ? "-" : "";
    uint32_t abs_mc = (mc < 0) ? (uint32_t)(-(int64_t)mc) : (uint32_t)mc;
    snprintf(buf, len, "%s%" PRIu32 ".%02" PRIu32, sign, abs_mc / 1000U, (abs_mc % 1000U) / 10U);
}

esp_err_t board_verify_init(board_verify_ctx_t *ctx)
{
    if (ctx == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(ctx, 0, sizeof(*ctx));

    /* Board has on-board 2.2 kOhm pull-ups (R1, R2) to XIAO_3V3 */
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = (gpio_num_t)BASE_I2C_SDA_GPIO,
        .scl_io_num = (gpio_num_t)BASE_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };

    esp_err_t err = i2c_new_master_bus(&bus_cfg, &ctx->i2c_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed (SDA=GPIO%d, SCL=GPIO%d): %s",
                 BASE_I2C_SDA_GPIO, BASE_I2C_SCL_GPIO, esp_err_to_name(err));
        return err;
    }
    ctx->i2c_ready = true;

    err = tmp102_init(ctx->i2c_bus, BASE_I2C_ADDR_TMP102, BASE_I2C_FREQ_SAFE_HZ, &ctx->tmp102);
    if (err == ESP_OK) {
        ctx->tmp102_ready = true;
    } else {
        ESP_LOGE(TAG, "TMP102 handle add failed: %s", esp_err_to_name(err));
    }

    err = max17260_init(ctx->i2c_bus, BASE_I2C_ADDR_MAX17260, BASE_I2C_FREQ_SAFE_HZ,
                        BASE_RSENSE_MOHM, &ctx->max17260);
    if (err == ESP_OK) {
        ctx->max17260_ready = true;
    } else {
        ESP_LOGE(TAG, "MAX17260 handle add failed: %s", esp_err_to_name(err));
    }

    return ESP_OK;
}

void board_verify_deinit(board_verify_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }
    if (ctx->max17260_ready) {
        max17260_deinit(&ctx->max17260);
        ctx->max17260_ready = false;
    }
    if (ctx->tmp102_ready) {
        tmp102_deinit(&ctx->tmp102);
        ctx->tmp102_ready = false;
    }
    if (ctx->i2c_ready && ctx->i2c_bus != NULL) {
        i2c_del_master_bus(ctx->i2c_bus);
        ctx->i2c_bus = NULL;
        ctx->i2c_ready = false;
    }
}

void board_verify_print_info(void)
{
    esp_chip_info_t chip = {0};
    esp_chip_info(&chip);

    uint32_t flash_bytes = 0;
    esp_err_t flash_err = esp_flash_get_size(NULL, &flash_bytes);

    bool psram_ok = esp_psram_is_initialized();
    size_t psram_bytes = psram_ok ? esp_psram_get_size() : 0;

    printf("\n=== %s Minimal Hardware Verification Firmware ===\n", BASE_HW_REVISION);
    printf("Target Board : %s (ESP-IDF %s)\n", BASE_MCU_TARGET, esp_get_idf_version());
    printf("Chip         : ESP32-S3 rev %u.%u, %d cores, reset=%s\n",
           (unsigned)(chip.revision / 100), (unsigned)(chip.revision % 100),
           chip.cores, reset_reason_str(esp_reset_reason()));
    if (flash_err == ESP_OK) {
        printf("Flash        : %" PRIu32 " MB (%s)\n",
               flash_bytes / (1024U * 1024U),
               (flash_bytes == 8U * 1024U * 1024U) ? "matches XIAO-S3 8MB" : "unexpected size");
    } else {
        printf("Flash        : query failed (%s)\n", esp_err_to_name(flash_err));
    }
    printf("PSRAM        : %u MB (%s)\n",
           (unsigned)(psram_bytes / (1024U * 1024U)),
           psram_ok ? "initialized" : "NOT FOUND");
    printf("Pin Contract :\n");
    printf("  I2C0   : SDA=GPIO%d(D4), SCL=GPIO%d(D5), 2.2k pullups->XIAO_3V3, %lu kHz\n",
           BASE_I2C_SDA_GPIO, BASE_I2C_SCL_GPIO, (unsigned long)(BASE_I2C_FREQ_SAFE_HZ / 1000U));
    printf("           U5 TMP102=0x%02X (XIAO_3V3), U2 MAX17260=0x%02X (VBAT_CELL), 0x%02X free(ADS1115)\n",
           BASE_I2C_ADDR_TMP102, BASE_I2C_ADDR_MAX17260, BASE_I2C_ADDR_ADS1115_FREE);
    printf("  UART   : TX=GPIO%d(D6), RX=GPIO%d(D7) -> J_UART.3/4 & J_DEBUG_B.4/5\n",
           BASE_UART_TX_GPIO, BASE_UART_RX_GPIO);
    printf("  SPI2   : SCK=GPIO%d(D8), MISO=GPIO%d(D9), MOSI=GPIO%d(D10), CS=GPIO%d(D3)\n",
           BASE_SPI_SCK_GPIO, BASE_SPI_MISO_GPIO, BASE_SPI_MOSI_GPIO, BASE_SPI_CS_GPIO);
    printf("  ANALOG : D0=GPIO%d, D1=GPIO%d, D2=GPIO%d, D3=GPIO%d (SHARED with J_SPI.6!)\n",
           BASE_PIN_D0, BASE_PIN_D1, BASE_PIN_D2, BASE_PIN_D3);
    printf("  LED    : GPIO%d (active-%s)\n",
           BASE_PIN_USER_LED, BASE_USER_LED_ACTIVE_LEVEL == 0 ? "LOW" : "HIGH");
    printf("  NOTE   : J_I2C1-4 pinout is GND/3V3/SDA/SCL (Qwiic). Do NOT plug Grove directly.\n");
}

static const char *i2c_addr_note(uint8_t addr)
{
    switch (addr) {
        case BASE_I2C_ADDR_MAX17260:     return "U2 MAX17260SETD+ (Fuel Gauge, VBAT_CELL)";
        case BASE_I2C_ADDR_TMP102:       return "U5 TMP102AIDRLR  (Board Temp, XIAO_3V3)";
        case BASE_I2C_ADDR_ADS1115_FREE: return "External 0x48 (e.g. ADS1115, intentionally free on base)";
        default:                         return "External I2C device";
    }
}

esp_err_t board_verify_i2c_scan(const board_verify_ctx_t *ctx, uint8_t *out_count)
{
    if (ctx == NULL || !ctx->i2c_ready) {
        printf("[I2C] Bus not initialized.\n");
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t found = 0;
    uint8_t consecutive_timeouts = 0;
    bool seen_tmp102 = false;
    bool seen_max17260 = false;

    printf("\n[I2C Scan] SDA=GPIO%d, SCL=GPIO%d (%lu kHz, 0x08..0x77):\n",
           BASE_I2C_SDA_GPIO, BASE_I2C_SCL_GPIO, (unsigned long)(BASE_I2C_FREQ_SAFE_HZ / 1000U));

    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        esp_err_t err = i2c_master_probe(ctx->i2c_bus, addr, 50);
        if (err == ESP_OK) {
            consecutive_timeouts = 0;
            printf("  FOUND 0x%02X : %s\n", addr, i2c_addr_note(addr));
            found++;
            if (addr == BASE_I2C_ADDR_TMP102) {
                seen_tmp102 = true;
            } else if (addr == BASE_I2C_ADDR_MAX17260) {
                seen_max17260 = true;
            }
        } else if (err == ESP_ERR_TIMEOUT) {
            consecutive_timeouts++;
            if (consecutive_timeouts >= 2U) {
                printf("  ABORT: I2C bus timeout at 0x%02X - check SDA(GPIO%d)/SCL(GPIO%d) pull-ups (R1/R2) or bus short!\n",
                       addr, BASE_I2C_SDA_GPIO, BASE_I2C_SCL_GPIO);
                i2c_master_bus_reset(ctx->i2c_bus);
                if (out_count != NULL) {
                    *out_count = found;
                }
                return ESP_ERR_TIMEOUT;
            }
        } else {
            consecutive_timeouts = 0;
        }
    }

    printf("  Summary: %u device(s) found | U5 TMP102(0x49)=%s | U2 MAX17260(0x36)=%s\n",
           (unsigned)found,
           seen_tmp102 ? "ACK" : "MISSING(FAIL!)",
           seen_max17260 ? "ACK(Battery powered)" : "NACK(Expected if USB-only / no battery)");

    if (out_count != NULL) {
        *out_count = found;
    }
    return ESP_OK;
}

static esp_err_t read_temps_internal(const board_verify_ctx_t *ctx, bool verbose,
                                     tmp102_reading_t *out_tmp, bool *out_cfg_valid)
{
    if (out_cfg_valid != NULL) {
        *out_cfg_valid = false;
    }
    if (ctx == NULL || !ctx->tmp102_ready) {
        printf("[TEMP] I2C/TMP102 not initialized.\n");
        return ESP_ERR_INVALID_STATE;
    }

    uint16_t cfg = 0;
    tmp102_reading_t tmp = {0};
    esp_err_t err_cfg = tmp102_read_config(&ctx->tmp102, &cfg);
    esp_err_t err_tmp = tmp102_read_temperature(&ctx->tmp102, &tmp);

    if (err_cfg != ESP_OK || err_tmp != ESP_OK) {
        printf("[TMP102 @0x%02X] FAIL: cfg=%s, temp=%s\n",
               BASE_I2C_ADDR_TMP102, esp_err_to_name(err_cfg), esp_err_to_name(err_tmp));
        return (err_tmp != ESP_OK) ? err_tmp : err_cfg;
    }

    bool cfg_valid = tmp102_config_is_valid(cfg);
    tmp102_thermal_level_t level = tmp102_classify_thermal(
        tmp.temp_mc, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC);

    char t_buf[24];
    format_mc(tmp.temp_mc, t_buf, sizeof(t_buf));
    printf("[TMP102 @0x%02X] Temp=%s C (raw=0x%04X, %s-bit) | Cfg=0x%04X (%s) | Thermal=%s\n",
           BASE_I2C_ADDR_TMP102, t_buf, tmp.raw_word,
           tmp.extended_mode ? "13" : "12",
           cfg, cfg_valid ? "valid" : "INVALID!", thermal_level_str(level));

    /* Cross-check MAX17260 NTC1 & DieTemp when battery-powered */
    if (verbose && ctx->max17260_ready && max17260_probe(&ctx->max17260) == ESP_OK) {
        uint16_t raw_ntc = 0, raw_die = 0, max_cfg = 0;
        if (max17260_read_reg16(&ctx->max17260, MAX17260_REG_CONFIG, &max_cfg) == ESP_OK &&
            max17260_read_reg16(&ctx->max17260, MAX17260_REG_TEMP, &raw_ntc) == ESP_OK &&
            max17260_read_reg16(&ctx->max17260, MAX17260_REG_DIETEMP, &raw_die) == ESP_OK) {
            int32_t ntc_mc = max17260_raw_to_temp_mc(raw_ntc);
            int32_t die_mc = max17260_raw_to_temp_mc(raw_die);
            int32_t delta_mc = ntc_mc - tmp.temp_mc;
            char ntc_buf[24], die_buf[24], delta_buf[24];
            format_mc(ntc_mc, ntc_buf, sizeof(ntc_buf));
            format_mc(die_mc, die_buf, sizeof(die_buf));
            format_mc(delta_mc, delta_buf, sizeof(delta_buf));
            bool ntc_active = (max_cfg & MAX17260_CFG_TSEL_MASK) != 0U;
            bool ntc_delta_warn = ntc_active && (delta_mc > 10000 || delta_mc < -10000);
            printf("[MAX17260 Temp] %s=%s C | DieTemp=%s C | Delta(MAX-TMP102)=%s C%s\n",
                   ntc_active ? "NTC1(B3435)" : "Die(TSel=0)",
                   ntc_buf, die_buf, delta_buf,
                   ntc_delta_warn ? "  <-- WARN: >10C delta (check NTC1 soldering!)" : "");
        }
    }

    if (out_tmp != NULL) {
        *out_tmp = tmp;
    }
    if (out_cfg_valid != NULL) {
        *out_cfg_valid = cfg_valid;
    }
    return cfg_valid ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}

esp_err_t board_verify_read_temps(const board_verify_ctx_t *ctx, bool verbose)
{
    return read_temps_internal(ctx, verbose, NULL, NULL);
}

static esp_err_t read_battery_internal(const board_verify_ctx_t *ctx, bool apply_ez,
                                       uint32_t cap_mah, uint32_t ichg_ma, uint32_t vempty_mv,
                                       max17260_telemetry_t *out_telem)
{
    if (ctx == NULL || !ctx->max17260_ready) {
        printf("[BAT] MAX17260 handle not initialized.\n");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t probe_err = max17260_probe(&ctx->max17260);
    if (probe_err != ESP_OK) {
        printf("[MAX17260 @0x%02X] NOT PRESENT / UNPOWERED (%s)\n",
               BASE_I2C_ADDR_MAX17260, esp_err_to_name(probe_err));
        printf("  -> Expected in USB-only mode (U2 is powered by VBAT_CELL; Q2 blocks USB backfeed).\n");
        printf("  -> Connect a 1S Li-Ion cell (<=4.35V, verify J_BAT 1+/2- polarity!) to test U2.\n");
        return ESP_ERR_NOT_FOUND;
    }

    if (apply_ez) {
        max17260_ez_config_t ez_cfg = {
            .design_cap_mah = (cap_mah > 0U) ? cap_mah : BASE_BAT_DEFAULT_CAP_MAH,
            .ichg_term_ma = (ichg_ma > 0U) ? ichg_ma : BASE_BAT_DEFAULT_ICHGTERM_MA,
            .vempty_mv = (vempty_mv > 0U) ? vempty_mv : BASE_BAT_DEFAULT_VEMPTY_MV,
            .vrecovery_mv = BASE_BAT_DEFAULT_VRECOV_MV,
            .r100_ntc = false,       /* NTC1 is 10 kOhm */
            .vchg_high = false,      /* 4.2 V 1S Li-Ion */
            .model_id = 0,           /* Standard LiCoO2 */
            .use_external_ntc = true,/* Enable NTC1 B3435 on MAX_TH */
        };

        bool ran_ez = false;
        esp_err_t ez_err = max17260_ez_setup(&ctx->max17260, &ez_cfg, true, &ran_ez);
        if (ez_err != ESP_OK) {
            printf("[MAX17260 @0x%02X] EZ setup failed: %s\n", BASE_I2C_ADDR_MAX17260, esp_err_to_name(ez_err));
            return ez_err;
        }
        if (ran_ez) {
            /* ModelGauge m5 output registers become valid 351 ms after EZ config (Datasheet p.19) */
            printf("[MAX17260 @0x%02X] Applied EZ config (Cap=%" PRIu32 "mAh, IChgTerm=%" PRIu32 "mA, VEmpty=%" PRIu32 "mV); waiting 360 ms...\n",
                   BASE_I2C_ADDR_MAX17260, ez_cfg.design_cap_mah, ez_cfg.ichg_term_ma, ez_cfg.vempty_mv);
            vTaskDelay(pdMS_TO_TICKS(360));
        }
    }

    max17260_telemetry_t t = {0};
    esp_err_t err = max17260_read_telemetry(&ctx->max17260, &t);
    if (err != ESP_OK) {
        printf("[MAX17260 @0x%02X] Telemetry read failed: %s\n",
               BASE_I2C_ADDR_MAX17260, esp_err_to_name(err));
        return err;
    }

    max17260_vbat_band_t band = max17260_classify_vbat(t.vcell_mv);
    char ntc_buf[24], die_buf[24];
    format_mc(t.temp_mc, ntc_buf, sizeof(ntc_buf));
    format_mc(t.die_temp_mc, die_buf, sizeof(die_buf));

    printf("[MAX17260 @0x%02X] DevName=0x%04X | Status=0x%04X (POR=%u) | ModelCfg=0x%04X (CSEL=%u %s)\n",
           BASE_I2C_ADDR_MAX17260, t.dev_name, t.status, t.por_flag ? 1U : 0U,
           t.model_cfg, t.high_side_csel ? 1U : 0U,
           t.high_side_csel ? "HIGH-SIDE OK" : "LOW-SIDE?!");
    printf("  VCell    : %" PRIu32 " mV (Avg %" PRIu32 " mV) [%s]\n",
           t.vcell_mv, t.avg_vcell_mv, vbat_band_str(band));
    printf("  Current  : %" PRId32 " mA (Avg %" PRId32 " mA) | Power: %" PRId32 " mW (RSENSE=%u mOhm)\n",
           t.current_ma, t.avg_current_ma, t.power_mw, (unsigned)BASE_RSENSE_MOHM);
    printf("  SOC      : %" PRIu32 ".%02" PRIu32 "%% | RepCap: %" PRIu32 " / FullCap: %" PRIu32 " mAh\n",
           t.rep_soc_x100 / 100U, t.rep_soc_x100 % 100U, t.rep_cap_mah, t.full_cap_mah);
    printf("  Temp     : %s=%s C | Die=%s C | Config=0x%04X (TSel=%u, ETHRM=%u)\n",
           (t.config & MAX17260_CFG_TSEL_MASK) ? "NTC1" : "Die(TSel=0)",
           ntc_buf, die_buf, t.config,
           (t.config & MAX17260_CFG_TSEL_MASK) ? 1U : 0U,
           (t.config & MAX17260_CFG_ETHRM_MASK) ? 1U : 0U);
    if (t.por_flag) {
        printf("  NOTE     : Status.POR=1 (unconfigured). Run 'bat init <cap_mah> [ichg_ma] [vempty_mv]' to load EZ model & enable NTC1.\n");
    }
    if (t.current_ma < 0) {
        printf("  TTE      : %" PRIu32 " s (%.1f min)\n", t.tte_sec, (double)t.tte_sec / 60.0);
    } else if (t.current_ma > 0) {
        printf("  TTF      : %" PRIu32 " s (%.1f min)\n", t.ttf_sec, (double)t.ttf_sec / 60.0);
    }

    if (out_telem != NULL) {
        *out_telem = t;
    }
    return ESP_OK;
}

esp_err_t board_verify_read_battery(const board_verify_ctx_t *ctx, bool apply_ez,
                                    uint32_t cap_mah, uint32_t ichg_ma, uint32_t vempty_mv)
{
    return read_battery_internal(ctx, apply_ez, cap_mah, ichg_ma, vempty_mv, NULL);
}

esp_err_t board_verify_sample_analog(void)
{
    static const struct {
        const char *name;
        int gpio;
        adc_channel_t chan;
    } channels[4] = {
        { "D0 (J_ANALOG.3)", BASE_PIN_D0, ADC_CHANNEL_0 },
        { "D1 (J_ANALOG.4)", BASE_PIN_D1, ADC_CHANNEL_1 },
        { "D2 (J_ANALOG.5)", BASE_PIN_D2, ADC_CHANNEL_2 },
        { "D3 (J_ANALOG.6 / J_SPI.6)", BASE_PIN_D3, ADC_CHANNEL_3 },
    };

    adc_oneshot_unit_handle_t adc = NULL;
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };

    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &adc);
    if (err != ESP_OK) {
        printf("[ADC] ADC1 init failed: %s\n", esp_err_to_name(err));
        return err;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    adc_cali_handle_t cali = NULL;
    bool has_cali = false;
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_curve_fitting(&cali_cfg, &cali) == ESP_OK) {
        has_cali = true;
    }
#endif

    printf("\n[J_ANALOG Passive ADC1 Sample] (12 dB atten, 8-sample avg, cali=%s):\n",
           has_cali ? "curve-fit" : "raw-only");

    esp_err_t overall = ESP_OK;
    for (size_t i = 0; i < 4; ++i) {
        err = adc_oneshot_config_channel(adc, channels[i].chan, &chan_cfg);
        if (err != ESP_OK) {
            printf("  %-26s GPIO%d: config err (%s)\n",
                   channels[i].name, channels[i].gpio, esp_err_to_name(err));
            overall = err;
            continue;
        }
        int32_t sum = 0;
        int ok_samples = 0;
        for (int s = 0; s < 8; ++s) {
            int raw = 0;
            if (adc_oneshot_read(adc, channels[i].chan, &raw) == ESP_OK) {
                sum += raw;
                ok_samples++;
            }
        }
        if (ok_samples == 0) {
            printf("  %-26s GPIO%d: read failed\n", channels[i].name, channels[i].gpio);
            overall = ESP_FAIL;
            continue;
        }
        int avg_raw = (int)(sum / ok_samples);
        int mv = 0;
        if (has_cali && adc_cali_raw_to_voltage(cali, avg_raw, &mv) == ESP_OK) {
            printf("  %-26s GPIO%d: raw=%4d | %4d mV\n",
                   channels[i].name, channels[i].gpio, avg_raw, mv);
        } else {
            printf("  %-26s GPIO%d: raw=%4d\n", channels[i].name, channels[i].gpio, avg_raw);
        }
    }

#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    if (has_cali && cali != NULL) {
        adc_cali_delete_scheme_curve_fitting(cali);
    }
#endif
    adc_oneshot_del_unit(adc);
    return overall;
}

esp_err_t board_verify_gpio_read(void)
{
    static const struct {
        const char *label;
        int gpio;
    } pins[] = {
        { "D0 (J_ANALOG.3)", BASE_PIN_D0 },
        { "D1 (J_ANALOG.4)", BASE_PIN_D1 },
        { "D2 (J_ANALOG.5)", BASE_PIN_D2 },
        { "D3 (J_ANALOG.6 / J_SPI.6)", BASE_PIN_D3 },
        { "D6_TX (J_UART.3)", BASE_PIN_D6_TX },
        { "D7_RX (J_UART.4)", BASE_PIN_D7_RX },
        { "D8_SCK (J_SPI.3)", BASE_PIN_D8_SCK },
        { "D9_MISO (J_SPI.4)", BASE_PIN_D9_MISO },
        { "D10_MOSI (J_SPI.5)", BASE_PIN_D10_MOSI },
    };

    printf("\n[GPIO Passive Input Levels] (no drive applied):\n");
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << pins[i].gpio),
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        gpio_config(&cfg);
        int lvl = gpio_get_level((gpio_num_t)pins[i].gpio);
        printf("  %-26s GPIO%2d = %d\n", pins[i].label, pins[i].gpio, lvl);
    }
    return ESP_OK;
}

/*
 * Release pin to true High-Z floating input.
 * Note: ESP-IDF gpio_reset_pin() enables internal pull-up (~45 kOhm), which would
 * bias shared analog channels (e.g. D3/GPIO4 on J_ANALOG.6) if left enabled.
 */
static void release_pin_highz(int gpio)
{
    gpio_reset_pin((gpio_num_t)gpio);
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << gpio),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
}

esp_err_t board_verify_uart_loopback(void)
{
    printf("\n[UART Loopback] TX=GPIO%d(D6) -> RX=GPIO%d(D7) @115200 8N1\n",
           BASE_UART_TX_GPIO, BASE_UART_RX_GPIO);
    printf("  Precondition: short J_UART.3 <-> J_UART.4 (or J_DEBUG_B.4 <-> J_DEBUG_B.5).\n");

    const uart_port_t port = UART_NUM_1;
    uart_config_t cfg = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t err = uart_driver_install(port, 256, 256, 0, NULL, 0);
    if (err != ESP_OK) {
        printf("  FAIL: uart_driver_install: %s\n", esp_err_to_name(err));
        return err;
    }

    err = uart_param_config(port, &cfg);
    if (err == ESP_OK) {
        err = uart_set_pin(port, BASE_UART_TX_GPIO, BASE_UART_RX_GPIO,
                           UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    }
    if (err != ESP_OK) {
        uart_driver_delete(port);
        release_pin_highz(BASE_UART_TX_GPIO);
        release_pin_highz(BASE_UART_RX_GPIO);
        printf("  FAIL: uart config/pin: %s\n", esp_err_to_name(err));
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(5)); /* Allow pin-mux transition to settle before flushing RX */
    uart_flush_input(port);
    static const uint8_t tx_pat[] = "XIAO-BASE-V14.1-UART-LOOP-012345";
    const size_t pat_len = sizeof(tx_pat) - 1U;
    uint8_t rx_buf[64] = {0};

    int written = uart_write_bytes(port, (const char *)tx_pat, pat_len);
    uart_wait_tx_done(port, pdMS_TO_TICKS(100));
    int read_len = uart_read_bytes(port, rx_buf, pat_len, pdMS_TO_TICKS(150));

    uart_driver_delete(port);
    release_pin_highz(BASE_UART_TX_GPIO);
    release_pin_highz(BASE_UART_RX_GPIO);

    if (written == (int)pat_len && read_len == (int)pat_len &&
        memcmp(tx_pat, rx_buf, pat_len) == 0) {
        printf("  PASS: echoed %d/%u bytes exact match.\n", read_len, (unsigned)pat_len);
        return ESP_OK;
    }

    printf("  FAIL: wrote=%d, read=%d/%u bytes (missing jumper or wiring fault).\n",
           written, read_len, (unsigned)pat_len);
    return ESP_FAIL;
}

esp_err_t board_verify_spi_loopback(void)
{
    printf("\n[SPI2 Loopback] SCK=GPIO%d(D8), MISO=GPIO%d(D9), MOSI=GPIO%d(D10), CS=GPIO%d(D3) @1 MHz\n",
           BASE_SPI_SCK_GPIO, BASE_SPI_MISO_GPIO, BASE_SPI_MOSI_GPIO, BASE_SPI_CS_GPIO);
    printf("  Precondition: short J_SPI.4(MISO) <-> J_SPI.5(MOSI) and keep J_ANALOG.6 disconnected!\n");

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = BASE_SPI_MOSI_GPIO,
        .miso_io_num = BASE_SPI_MISO_GPIO,
        .sclk_io_num = BASE_SPI_SCK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 64,
    };

    esp_err_t err = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        printf("  FAIL: spi_bus_initialize: %s\n", esp_err_to_name(err));
        return err;
    }

    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 1000000, /* 1 MHz safe bring-up clock */
        .mode = 0,
        .spics_io_num = BASE_SPI_CS_GPIO,
        .queue_size = 1,
    };

    spi_device_handle_t dev = NULL;
    err = spi_bus_add_device(SPI2_HOST, &dev_cfg, &dev);
    if (err != ESP_OK) {
        spi_bus_free(SPI2_HOST);
        release_pin_highz(BASE_SPI_SCK_GPIO);
        release_pin_highz(BASE_SPI_MISO_GPIO);
        release_pin_highz(BASE_SPI_MOSI_GPIO);
        release_pin_highz(BASE_SPI_CS_GPIO);
        printf("  FAIL: spi_bus_add_device: %s\n", esp_err_to_name(err));
        return err;
    }

    /* DMA-capable 4-byte aligned DRAM buffers (avoid Flash .rodata for GDMA) */
    DMA_ATTR static uint8_t tx_buf[16] = {
        0xA5, 0x5A, 0x14, 0x01, 0xDE, 0xAD, 0xBE, 0xEF,
        0x00, 0xFF, 0x3C, 0xC3, 0x12, 0x34, 0x56, 0x78
    };
    DMA_ATTR static uint8_t rx_buf[16];
    memset(rx_buf, 0, sizeof(rx_buf));

    spi_transaction_t trans = {
        .length = sizeof(tx_buf) * 8U,
        .tx_buffer = tx_buf,
        .rx_buffer = rx_buf,
    };

    err = spi_device_transmit(dev, &trans);
    spi_bus_remove_device(dev);
    spi_bus_free(SPI2_HOST);
    release_pin_highz(BASE_SPI_SCK_GPIO);
    release_pin_highz(BASE_SPI_MISO_GPIO);
    release_pin_highz(BASE_SPI_MOSI_GPIO);
    release_pin_highz(BASE_SPI_CS_GPIO);

    if (err != ESP_OK) {
        printf("  FAIL: spi_device_transmit: %s\n", esp_err_to_name(err));
        return err;
    }

    if (memcmp(tx_buf, rx_buf, sizeof(tx_buf)) == 0) {
        printf("  PASS: 16/16 bytes full-duplex loopback exact match.\n");
        return ESP_OK;
    }

    printf("  FAIL: data mismatch (rx[0..3]=%02X %02X %02X %02X; check MISO<->MOSI jumper).\n",
           rx_buf[0], rx_buf[1], rx_buf[2], rx_buf[3]);
    return ESP_FAIL;
}

esp_err_t board_verify_run_selftest(const board_verify_ctx_t *ctx, board_selftest_summary_t *out_summary)
{
    board_selftest_summary_t s = {0};

    board_verify_print_info();
    s.i2c_scan_ok = (board_verify_i2c_scan(ctx, &s.i2c_device_count) == ESP_OK);

    /* 1. Conditional U2 MAX17260 (0x36 on VBAT_CELL) -- strictly read-only in selftest
     *    so boot never silently writes assumed capacity or clears Status.POR. */
    max17260_telemetry_t bat_telem = {0};
    esp_err_t bat_err = read_battery_internal(
        ctx, false, 0U, 0U, 0U, &bat_telem);
    if (bat_err == ESP_OK) {
        s.max17260_present = true;
        s.max17260_ok = true;
        s.max17260_por_pending = bat_telem.por_flag;
        s.max17260_csel_warn = !bat_telem.high_side_csel;
        max17260_vbat_band_t band = max17260_classify_vbat(bat_telem.vcell_mv);
        s.max17260_vbat_warn = (band != MAX17260_VBAT_NORMAL);
    } else if (bat_err == ESP_ERR_NOT_FOUND) {
        s.max17260_present = false;
        s.max17260_ok = true; /* Expected in USB-only mode */
    } else {
        s.max17260_present = true;
        s.max17260_ok = false;
    }

    /* 2. Required U5 TMP102 (0x49 on XIAO_3V3) + NTC1 thermal delta check */
    tmp102_reading_t tmp = {0};
    bool tmp_cfg_valid = false;
    if (read_temps_internal(ctx, s.max17260_present && s.max17260_ok, &tmp, &tmp_cfg_valid) == ESP_OK &&
        tmp_cfg_valid) {
        s.tmp102_ok = true;
        tmp102_thermal_level_t lvl = tmp102_classify_thermal(
            tmp.temp_mc, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC);
        s.tmp102_thermal_warn = (lvl == TMP102_THERMAL_WARN);
        s.tmp102_thermal_crit = (lvl == TMP102_THERMAL_CRIT);
    }

    /* 3. Passive J_ANALOG ADC1 */
    s.adc_ok = (board_verify_sample_analog() == ESP_OK);

    /* Summary & LED status */
    printf("\n================ SELFTEST SUMMARY (%s) ================\n", BASE_HW_REVISION);
    printf("  I2C0 Bus Scan              : %s (%u device(s))\n",
           s.i2c_scan_ok ? "PASS" : "FAIL (bus error/timeout)",
           (unsigned)s.i2c_device_count);
    printf("  U5 TMP102 (0x49, XIAO_3V3) : %s\n",
           !s.tmp102_ok ? "FAIL" :
           s.tmp102_thermal_crit ? "FAIL (OVER-TEMP >=85C)" :
           s.tmp102_thermal_warn ? "WARN (>=75C)" : "PASS");
    printf("  U2 MAX17260 (0x36, VBAT)   : %s\n",
           !s.max17260_present ? "SKIP (USB-only / no battery)" :
           !s.max17260_ok ? "FAIL" :
           s.max17260_vbat_warn ? "WARN (VBAT outside 3.00-4.275V)" :
           s.max17260_csel_warn ? "WARN (CSEL=0, expected high-side!)" :
           s.max17260_por_pending ? "PASS (POR=1, run 'bat init <cap_mah>')" : "PASS");
    printf("  J_ANALOG Passive ADC1      : %s\n", s.adc_ok ? "PASS" : "FAIL");
    printf("  Bench Loopback Tests       : run 'uart-loop' and 'spi-loop' with jumpers\n");
    printf("===================================================================\n");

    if (!s.i2c_scan_ok || !s.tmp102_ok || s.tmp102_thermal_crit || !s.max17260_ok || !s.adc_ok) {
        board_led_set_mode(LED_MODE_HEARTBEAT_FAIL);
    } else if (s.tmp102_thermal_warn || s.max17260_vbat_warn || s.max17260_csel_warn) {
        board_led_set_mode(LED_MODE_HEARTBEAT_WARN);
    } else {
        board_led_set_mode(LED_MODE_HEARTBEAT_OK);
    }

    if (out_summary != NULL) {
        *out_summary = s;
    }
    return (s.i2c_scan_ok && s.tmp102_ok && !s.tmp102_thermal_crit &&
            s.max17260_ok && s.adc_ok) ? ESP_OK : ESP_FAIL;
}
