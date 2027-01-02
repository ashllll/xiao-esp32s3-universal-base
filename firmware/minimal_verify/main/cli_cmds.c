#include "cli_cmds.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>

#include "base_v14_1_pins.h"
#include "esp_console.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static board_verify_ctx_t *s_ctx = NULL;

static bool parse_u32(const char *str, uint32_t *out)
{
    if (str == NULL || *str == '\0' || out == NULL) {
        return false;
    }
    /* Reject leading whitespace and +/- signs (strtoul silently wraps negative values) */
    if (!isdigit((unsigned char)str[0])) {
        return false;
    }
    errno = 0;
    char *end = NULL;
    unsigned long v = strtoul(str, &end, 0);
    if (errno != 0 || end == str || *end != '\0' || v > (unsigned long)UINT32_MAX) {
        return false;
    }
    *out = (uint32_t)v;
    return true;
}

static int cmd_info(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    board_verify_print_info();
    return 0;
}

static int cmd_selftest(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_run_selftest(s_ctx, NULL) == ESP_OK) ? 0 : 1;
}

static int cmd_i2c_scan(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_i2c_scan(s_ctx, NULL) == ESP_OK) ? 0 : 1;
}

static int cmd_temp(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_read_temps(s_ctx, true) == ESP_OK) ? 0 : 1;
}

static int cmd_bat(int argc, char **argv)
{
    bool apply_ez = false;
    uint32_t cap_mah = BASE_BAT_DEFAULT_CAP_MAH;
    uint32_t ichg_ma = BASE_BAT_DEFAULT_ICHGTERM_MA;
    uint32_t vempty_mv = BASE_BAT_DEFAULT_VEMPTY_MV;

    if (argc >= 2 && strcmp(argv[1], "init") == 0) {
        apply_ez = true;
        if (argc < 3 || argc >= 6) {
            printf("Usage: bat [init <cap_mah> [ichg_ma] [vempty_mv]]\n");
            return 1;
        }
        if (!parse_u32(argv[2], &cap_mah)) {
            printf("Usage: bat [init <cap_mah> [ichg_ma] [vempty_mv]]\n");
            return 1;
        }
        if (argc >= 4 && !parse_u32(argv[3], &ichg_ma)) {
            printf("Usage: bat [init <cap_mah> [ichg_ma] [vempty_mv]]\n");
            return 1;
        }
        if (argc >= 5 && !parse_u32(argv[4], &vempty_mv)) {
            printf("Usage: bat [init <cap_mah> [ichg_ma] [vempty_mv]]\n");
            return 1;
        }
        if (!max17260_ez_params_valid_for_rsense(cap_mah, ichg_ma, vempty_mv,
                                                 BASE_BAT_DEFAULT_VRECOV_MV, BASE_RSENSE_MOHM)) {
            printf("Invalid EZ parameters for RSENSE=%u mOhm. Allowed ranges:\n"
                   "  cap_mah   : %u..%u mAh\n"
                   "  ichg_ma   : %u..%u mA\n"
                   "  vempty_mv : %u..%u mV (must be < vrecovery %u mV)\n",
                   (unsigned)BASE_RSENSE_MOHM,
                   (unsigned)MAX17260_CAP_MIN_MAH, (unsigned)MAX17260_CAP_MAX_MAH,
                   (unsigned)MAX17260_ICHG_MIN_MA, (unsigned)MAX17260_ICHG_MAX_MA,
                   (unsigned)MAX17260_VEMPTY_MIN_MV, (unsigned)MAX17260_VEMPTY_MAX_MV,
                   (unsigned)BASE_BAT_DEFAULT_VRECOV_MV);
            return 1;
        }
    } else if (argc >= 2) {
        printf("Usage: bat [init <cap_mah> [ichg_ma] [vempty_mv]]\n");
        return 1;
    }

    return (board_verify_read_battery(s_ctx, apply_ez, cap_mah, ichg_ma, vempty_mv) == ESP_OK) ? 0 : 1;
}

static int cmd_adc(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_sample_analog() == ESP_OK) ? 0 : 1;
}

static int cmd_gpio_read(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_gpio_read() == ESP_OK) ? 0 : 1;
}

static int cmd_uart_loop(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_uart_loopback() == ESP_OK) ? 0 : 1;
}

static int cmd_spi_loop(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return (board_verify_spi_loopback() == ESP_OK) ? 0 : 1;
}

static int cmd_led(int argc, char **argv)
{
    if (argc != 2) {
        printf("Usage: led <on|off|ok|warn|fail>\n");
        return 1;
    }
    if (strcmp(argv[1], "on") == 0) {
        board_led_set_mode(LED_MODE_ON);
    } else if (strcmp(argv[1], "off") == 0) {
        board_led_set_mode(LED_MODE_OFF);
    } else if (strcmp(argv[1], "ok") == 0 || strcmp(argv[1], "blink") == 0) {
        board_led_set_mode(LED_MODE_HEARTBEAT_OK);
    } else if (strcmp(argv[1], "warn") == 0) {
        board_led_set_mode(LED_MODE_HEARTBEAT_WARN);
    } else if (strcmp(argv[1], "fail") == 0) {
        board_led_set_mode(LED_MODE_HEARTBEAT_FAIL);
    } else {
        printf("Unknown mode '%s'. Usage: led <on|off|ok|warn|fail>\n", argv[1]);
        return 1;
    }
    printf("LED mode set to '%s'.\n", argv[1]);
    return 0;
}

#define WATCH_MAX_DURATION_MS  600000ULL /* 10 minutes max */
#define WATCH_POLL_SLICE_MS    50U
#define WATCH_MAX_DRAIN_BYTES  64

static void watch_drain_stdin(void)
{
    for (int i = 0; i < WATCH_MAX_DRAIN_BYTES; ++i) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        struct timeval tv = { .tv_sec = 0, .tv_usec = 0 };
        int ready = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
        if (ready <= 0 || !FD_ISSET(STDIN_FILENO, &rfds)) {
            break;
        }
        char ch = 0;
        if (read(STDIN_FILENO, &ch, 1) <= 0) {
            break;
        }
    }
}

static bool watch_wait_interruptible(uint32_t wait_ms)
{
    uint32_t remaining = wait_ms;
    while (remaining > 0U) {
        uint32_t slice = (remaining > WATCH_POLL_SLICE_MS) ? WATCH_POLL_SLICE_MS : remaining;
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        struct timeval tv = {
            .tv_sec = (time_t)(slice / 1000U),
            .tv_usec = (suseconds_t)((slice % 1000U) * 1000U),
        };
        int ready = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
        if (ready > 0 && FD_ISSET(STDIN_FILENO, &rfds)) {
            char ch = 0;
            ssize_t n = read(STDIN_FILENO, &ch, 1);
            (void)n;
            /* Drain any multi-byte escape sequence or CRLF pair so REPL starts clean */
            watch_drain_stdin();
            return true;
        }
        if (ready < 0) {
            /* Fallback if VFS select is unavailable */
            vTaskDelay(pdMS_TO_TICKS(slice));
        }
        remaining -= slice;
    }
    return false;
}

static int cmd_watch(int argc, char **argv)
{
    uint32_t count = 10;
    uint32_t period_ms = 1000;

    if (argc >= 2 && (!parse_u32(argv[1], &count) || count == 0U || count > 3000U)) {
        printf("Usage: watch [count 1..3000] [period_ms 200..60000] (total <= 10 min)\n");
        return 1;
    }
    if (argc >= 3 && (!parse_u32(argv[2], &period_ms) || period_ms < 200U || period_ms > 60000U)) {
        printf("Usage: watch [count 1..3000] [period_ms 200..60000] (total <= 10 min)\n");
        return 1;
    }
    if (argc >= 4) {
        printf("Usage: watch [count 1..3000] [period_ms 200..60000] (total <= 10 min)\n");
        return 1;
    }
    if ((uint64_t)count * (uint64_t)period_ms > WATCH_MAX_DURATION_MS) {
        printf("Watch duration exceeds 10 min cap (count * period_ms <= %llu ms).\n",
               (unsigned long long)WATCH_MAX_DURATION_MS);
        return 1;
    }

    /* Discard any leftover trailing LF from a CRLF Enter sent by the host terminal */
    watch_drain_stdin();

    printf("Watching telemetry (%lu samples, %lu ms period; press any key to stop)...\n",
           (unsigned long)count, (unsigned long)period_ms);
    for (uint32_t i = 1; i <= count; ++i) {
        printf("\n--- Sample %lu/%lu ---\n", (unsigned long)i, (unsigned long)count);
        bool bat_present = (s_ctx != NULL && s_ctx->max17260_ready &&
                            max17260_probe(&s_ctx->max17260) == ESP_OK);
        board_verify_read_temps(s_ctx, false);
        if (bat_present) {
            board_verify_read_battery(s_ctx, false, 0U, 0U, 0U);
        } else {
            printf("[MAX17260 @0x%02X] USB-only / no battery\n", BASE_I2C_ADDR_MAX17260);
        }
        if (i < count && watch_wait_interruptible(period_ms)) {
            printf("\nWatch stopped by user.\n");
            break;
        }
    }
    return 0;
}

esp_err_t cli_cmds_register_all(board_verify_ctx_t *ctx)
{
    s_ctx = ctx;

    static const esp_console_cmd_t cmds[] = {
        {
            .command = "info",
            .help = "Print chip, Flash, PSRAM and v14.1 hardware pin contract",
            .func = &cmd_info,
        },
        {
            .command = "selftest",
            .help = "Run non-destructive board bring-up self-test",
            .func = &cmd_selftest,
        },
        {
            .command = "i2c-scan",
            .help = "Scan I2C0 bus (GPIO5=SDA, GPIO6=SCL) for 0x08..0x77",
            .func = &cmd_i2c_scan,
        },
        {
            .command = "temp",
            .help = "Read U5 TMP102 (0x49) and U2 MAX17260 NTC1/Die temperatures",
            .func = &cmd_temp,
        },
        {
            .command = "bat",
            .help = "Read U2 MAX17260 (0x36) fuel gauge, or 'bat init <cap_mah> [ichg_ma] [vempty_mv]'",
            .func = &cmd_bat,
        },
        {
            .command = "adc",
            .help = "Sample J_ANALOG passive ADC1 channels D0..D3 (GPIO1..4)",
            .func = &cmd_adc,
        },
        {
            .command = "gpio-read",
            .help = "Passively read digital input levels on D0..D3 and D6..D10",
            .func = &cmd_gpio_read,
        },
        {
            .command = "uart-loop",
            .help = "Test J_UART/J_DEBUG_B loopback (short D6_TX <-> D7_RX first)",
            .func = &cmd_uart_loop,
        },
        {
            .command = "spi-loop",
            .help = "Test J_SPI full-duplex loopback (short MISO <-> MOSI, disconnect J_ANALOG.6)",
            .func = &cmd_spi_loop,
        },
        {
            .command = "led",
            .help = "Control XIAO USER_LED (GPIO21): led <on|off|ok|warn|fail>",
            .func = &cmd_led,
        },
        {
            .command = "watch",
            .help = "Periodic telemetry dump: watch [count] [period_ms]",
            .func = &cmd_watch,
        },
    };

    for (size_t i = 0; i < sizeof(cmds) / sizeof(cmds[0]); ++i) {
        esp_err_t err = esp_console_cmd_register(&cmds[i]);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}
