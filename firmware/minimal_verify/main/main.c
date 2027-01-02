#include <stdio.h>

#include "base_v14_1_pins.h"
#include "board_verify.h"
#include "cli_cmds.h"
#include "esp_console.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "app_main";
static board_verify_ctx_t s_board_ctx;

void app_main(void)
{
    /* Start status LED heartbeat immediately for visual liveness even before USB attaches */
    board_led_init_task();

    /* Give host USB Serial/JTAG monitor brief time to enumerate after reset */
    vTaskDelay(pdMS_TO_TICKS(1500));

    /* Non-fatal peripheral initialization (never reboot-loop on hardware fault) */
    esp_err_t init_err = board_verify_init(&s_board_ctx);
    if (init_err != ESP_OK) {
        ESP_LOGE(TAG, "Board I2C init failed (%s); entering degraded CLI mode", esp_err_to_name(init_err));
        board_led_set_mode(LED_MODE_HEARTBEAT_FAIL);
    }

    /* Run non-destructive bring-up self-test once on boot */
    board_verify_run_selftest(&s_board_ctx, NULL);

    /* Launch interactive USB Serial/JTAG console REPL */
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_cfg = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_cfg.prompt = "xiao-v14.1> ";
    repl_cfg.max_cmdline_length = 256;
    repl_cfg.task_stack_size = 6144;

    esp_err_t err = esp_console_new_repl_stdio(&repl_cfg, &repl);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Console REPL init failed: %s (staying idle with LED heartbeat)", esp_err_to_name(err));
        return;
    }

    err = esp_console_register_help_command();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Register 'help' failed: %s", esp_err_to_name(err));
    }

    err = cli_cmds_register_all(&s_board_ctx);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CLI command registration failed: %s", esp_err_to_name(err));
    }

    printf("\nInteractive CLI ready. Type 'help' to list verification commands.\n");
    err = esp_console_start_repl(repl);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Console REPL start failed: %s", esp_err_to_name(err));
    }
}
