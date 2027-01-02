#include "tmp102.h"

#include <string.h>

#define TMP102_DEFAULT_TIMEOUT_MS 100

esp_err_t tmp102_init(i2c_master_bus_handle_t bus, uint8_t addr_7bit, uint32_t scl_hz, tmp102_handle_t *out_handle)
{
    if (bus == NULL || out_handle == NULL || scl_hz == 0U) {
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
    out_handle->addr = addr_7bit;
    out_handle->timeout_ms = TMP102_DEFAULT_TIMEOUT_MS;
    return ESP_OK;
}

esp_err_t tmp102_deinit(tmp102_handle_t *handle)
{
    if (handle == NULL || handle->dev == NULL) {
        return ESP_OK;
    }
    esp_err_t err = i2c_master_bus_rm_device(handle->dev);
    handle->dev = NULL;
    return err;
}

esp_err_t tmp102_read_reg16(const tmp102_handle_t *handle, uint8_t reg, uint16_t *out_val)
{
    if (handle == NULL || handle->dev == NULL || out_val == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t rx[2] = {0};
    esp_err_t err = i2c_master_transmit_receive(handle->dev, &reg, 1, rx, sizeof(rx), handle->timeout_ms);
    if (err != ESP_OK) {
        return err;
    }

    *out_val = tmp102_unpack_be16(rx);
    return ESP_OK;
}

esp_err_t tmp102_write_reg16(const tmp102_handle_t *handle, uint8_t reg, uint16_t val)
{
    if (handle == NULL || handle->dev == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[3];
    tx[0] = reg;
    tmp102_pack_be16(val, &tx[1]);
    return i2c_master_transmit(handle->dev, tx, sizeof(tx), handle->timeout_ms);
}

esp_err_t tmp102_read_config(const tmp102_handle_t *handle, uint16_t *out_cfg)
{
    return tmp102_read_reg16(handle, TMP102_REG_CONFIG, out_cfg);
}

esp_err_t tmp102_read_temperature(const tmp102_handle_t *handle, tmp102_reading_t *out_reading)
{
    if (out_reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint16_t raw = 0;
    esp_err_t err = tmp102_read_reg16(handle, TMP102_REG_TEMP, &raw);
    if (err != ESP_OK) {
        return err;
    }
    tmp102_decode_temp_word(raw, out_reading);
    return ESP_OK;
}
