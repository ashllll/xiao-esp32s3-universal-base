/*
 * Interactive Bring-up CLI Commands (USB Serial/JTAG)
 */
#pragma once

#include "board_verify.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t cli_cmds_register_all(board_verify_ctx_t *ctx);

#ifdef __cplusplus
}
#endif
