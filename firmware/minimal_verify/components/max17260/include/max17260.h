/*
 * ADI/Maxim MAX17260 ESP-IDF v6.1 I2C Master Driver
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "max17260_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    i2c_master_dev_handle_t dev;
    i2c_master_bus_handle_t bus;
    uint8_t addr;
    uint32_t rsense_mohm;
    int timeout_ms;
} max17260_handle_t;

typedef struct {
    uint32_t design_cap_mah;
    uint32_t ichg_term_ma;
    uint32_t vempty_mv;
    uint32_t vrecovery_mv;
    bool r100_ntc;          /* false = 10 kOhm NTC1 (v14.1 board) */
    bool vchg_high;         /* false = 4.2 V Li-Ion */
    uint8_t model_id;       /* 0 = standard LiCoO2 */
    bool use_external_ntc;  /* true = enable NTC1 on TH pin */
} max17260_ez_config_t;

typedef struct {
    uint16_t dev_name;
    uint16_t status;
    uint16_t config;
    uint16_t model_cfg;
    uint32_t vcell_mv;
    uint32_t avg_vcell_mv;
    int32_t current_ma;
    int32_t avg_current_ma;
    int32_t power_mw;
    uint32_t rep_soc_x100;  /* 0.01% units, e.g. 8750 = 87.50% */
    uint32_t rep_cap_mah;
    uint32_t full_cap_mah;
    int32_t temp_mc;        /* NTC1 temp when Config.TSel=1, else die temp */
    int32_t die_temp_mc;    /* Always internal die temperature */
    uint32_t tte_sec;
    uint32_t ttf_sec;
    bool por_flag;
    bool high_side_csel;
} max17260_telemetry_t;

esp_err_t max17260_init(i2c_master_bus_handle_t bus, uint8_t addr_7bit, uint32_t scl_hz,
                        uint32_t rsense_mohm, max17260_handle_t *out_handle);
esp_err_t max17260_deinit(max17260_handle_t *handle);

esp_err_t max17260_probe(const max17260_handle_t *handle);
esp_err_t max17260_read_reg16(const max17260_handle_t *handle, uint8_t reg, uint16_t *out_val);
esp_err_t max17260_write_reg16(const max17260_handle_t *handle, uint8_t reg, uint16_t val);

/**
 * Run ModelGauge m5 EZ initialization sequence (per UG6595).
 * If force == false, only executes full EZ reload when Status.POR == 1,
 * while still ensuring Config.TSel/ETHRM matches cfg->use_external_ntc.
 * Sets *out_ran_ez = true if a full EZ reload was performed.
 */
esp_err_t max17260_ez_setup(const max17260_handle_t *handle, const max17260_ez_config_t *cfg,
                            bool force, bool *out_ran_ez);

esp_err_t max17260_read_telemetry(const max17260_handle_t *handle, max17260_telemetry_t *out);

#ifdef __cplusplus
}
#endif
