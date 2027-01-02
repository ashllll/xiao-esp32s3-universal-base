/*
 * TI TMP102 ESP-IDF v6.1 I2C Master Driver
 */
#pragma once

#include <stdint.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "tmp102_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    i2c_master_dev_handle_t dev;
    uint8_t addr;
    int timeout_ms;
} tmp102_handle_t;

esp_err_t tmp102_init(i2c_master_bus_handle_t bus, uint8_t addr_7bit, uint32_t scl_hz, tmp102_handle_t *out_handle);
esp_err_t tmp102_deinit(tmp102_handle_t *handle);

esp_err_t tmp102_read_reg16(const tmp102_handle_t *handle, uint8_t reg, uint16_t *out_val);
esp_err_t tmp102_write_reg16(const tmp102_handle_t *handle, uint8_t reg, uint16_t val);

esp_err_t tmp102_read_config(const tmp102_handle_t *handle, uint16_t *out_cfg);
esp_err_t tmp102_read_temperature(const tmp102_handle_t *handle, tmp102_reading_t *out_reading);

#ifdef __cplusplus
}
#endif
