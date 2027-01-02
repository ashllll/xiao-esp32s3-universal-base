/*
 * XIAO ESP32-S3 Universal Baseboard v14.1 -- Minimal Hardware Verification Engine
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "max17260.h"
#include "tmp102.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LED_MODE_OFF = 0,
    LED_MODE_ON,
    LED_MODE_HEARTBEAT_OK,   /* Slow 1 Hz pulse: board healthy */
    LED_MODE_HEARTBEAT_WARN, /* Double blink: warning (e.g., high temp / battery out of band) */
    LED_MODE_HEARTBEAT_FAIL, /* Fast 5 Hz blink: required hardware check failed (e.g., TMP102 NACK) */
} board_led_mode_t;

typedef struct {
    i2c_master_bus_handle_t i2c_bus;
    tmp102_handle_t tmp102;
    max17260_handle_t max17260;
    bool i2c_ready;
    bool tmp102_ready;
    bool max17260_ready;
} board_verify_ctx_t;

typedef struct {
    bool i2c_scan_ok;
    bool tmp102_ok;
    bool tmp102_thermal_warn;
    bool tmp102_thermal_crit;
    bool max17260_present;
    bool max17260_ok;
    bool max17260_por_pending;
    bool max17260_csel_warn;
    bool max17260_vbat_warn;
    bool adc_ok;
    uint8_t i2c_device_count;
} board_selftest_summary_t;

esp_err_t board_verify_init(board_verify_ctx_t *ctx);
void board_verify_deinit(board_verify_ctx_t *ctx);

void board_led_init_task(void);
void board_led_set_mode(board_led_mode_t mode);

void board_verify_print_info(void);
esp_err_t board_verify_i2c_scan(const board_verify_ctx_t *ctx, uint8_t *out_count);
esp_err_t board_verify_read_temps(const board_verify_ctx_t *ctx, bool verbose);
esp_err_t board_verify_read_battery(const board_verify_ctx_t *ctx, bool apply_ez,
                                    uint32_t cap_mah, uint32_t ichg_ma, uint32_t vempty_mv);
esp_err_t board_verify_sample_analog(void);
esp_err_t board_verify_gpio_read(void);
esp_err_t board_verify_uart_loopback(void);
esp_err_t board_verify_spi_loopback(void);
esp_err_t board_verify_run_selftest(const board_verify_ctx_t *ctx, board_selftest_summary_t *out_summary);

#ifdef __cplusplus
}
#endif
