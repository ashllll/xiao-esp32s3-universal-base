/*
 * XIAO ESP32-S3 Universal Baseboard v14.1 -- Hardware Pin & Electrical Contract
 *
 * Single source of truth aligned with:
 *   - hardware/XIAO-UNIVERSAL-BASE/design/v14.1-pin-net-contract.json
 *   - hardware/XIAO-UNIVERSAL-BASE/docs/design-specification.md
 *   - Seeed XIAO ESP32-S3 official schematic v1.2 (hw-docs)
 *
 * WARNING: Only compatible with Seeed XIAO ESP32-S3 (not C3/C6).
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BASE_HW_REVISION             "XIAO-BASE-V14.1"
#define BASE_MCU_TARGET              "Seeed XIAO ESP32-S3"

/* --------------------------------------------------------------------------
 * J_XIAO_L / J_XIAO_R <-> ESP32-S3 GPIO Mapping
 * -------------------------------------------------------------------------- */
#define BASE_PIN_D0                  1   /* J_XIAO_L.1  | J_ANALOG.3 | ADC1_CH0 */
#define BASE_PIN_D1                  2   /* J_XIAO_L.2  | J_ANALOG.4 | ADC1_CH1 */
#define BASE_PIN_D2                  3   /* J_XIAO_L.3  | J_ANALOG.5 | ADC1_CH2 */
#define BASE_PIN_D3                  4   /* J_XIAO_L.4  | SHARED: J_ANALOG.6 & J_SPI.6 (CS) */
#define BASE_PIN_D4_SDA              5   /* J_XIAO_L.5  | I2C SDA (R1=2.2k -> XIAO_3V3) */
#define BASE_PIN_D5_SCL              6   /* J_XIAO_L.6  | I2C SCL (R2=2.2k -> XIAO_3V3) */
#define BASE_PIN_D6_TX               43  /* J_XIAO_L.7  | J_UART.3 & J_DEBUG_B.4 */
#define BASE_PIN_D7_RX               44  /* J_XIAO_R.7  | J_UART.4 & J_DEBUG_B.5 */
#define BASE_PIN_D8_SCK              7   /* J_XIAO_R.6  | J_SPI.3 */
#define BASE_PIN_D9_MISO             8   /* J_XIAO_R.5  | J_SPI.4 */
#define BASE_PIN_D10_MOSI            9   /* J_XIAO_R.4  | J_SPI.5 */

/* On-module Seeed XIAO ESP32-S3 resources */
#define BASE_PIN_USER_LED            21  /* Active-LOW yellow user LED on XIAO ESP32-S3 */
#define BASE_USER_LED_ACTIVE_LEVEL   0
#define BASE_PIN_USB_DN              19  /* Native USB Full-Speed D- (TP_DM / J_DEBUG_B.2) */
#define BASE_PIN_USB_DP              20  /* Native USB Full-Speed D+ (TP_DP / J_DEBUG_B.1) */

/* Functional aliases matching schematic net names */
#define BASE_I2C_SDA_GPIO            BASE_PIN_D4_SDA
#define BASE_I2C_SCL_GPIO            BASE_PIN_D5_SCL
#define BASE_UART_TX_GPIO            BASE_PIN_D6_TX
#define BASE_UART_RX_GPIO            BASE_PIN_D7_RX
#define BASE_SPI_SCK_GPIO            BASE_PIN_D8_SCK
#define BASE_SPI_MISO_GPIO           BASE_PIN_D9_MISO
#define BASE_SPI_MOSI_GPIO           BASE_PIN_D10_MOSI
#define BASE_SPI_CS_GPIO             BASE_PIN_D3  /* Shared with J_ANALOG.6 - never use simultaneously */

/* --------------------------------------------------------------------------
 * On-Board I2C Bus Specification
 *   Pull-ups: R1=2.2 kOhm, R2=2.2 kOhm to XIAO_3V3
 *   Headers:  J_I2C1..J_I2C4 = 1:GND / 2:EXT_3V3 / 3:D4_SDA / 4:D5_SCL (Qwiic/STEMMA order)
 * -------------------------------------------------------------------------- */
#define BASE_I2C_FREQ_SAFE_HZ        100000U  /* Conservative bring-up frequency */
#define BASE_I2C_FREQ_FAST_HZ        400000U  /* Both TMP102 & MAX17260 support <=400 kHz */

#define BASE_I2C_ADDR_MAX17260       0x36U    /* U2 MAX17260SETD+ (VBAT_CELL domain: NACK when USB-only!) */
#define BASE_I2C_ADDR_ADS1115_FREE   0x48U    /* Intentionally reserved/free for external ADS1115 */
#define BASE_I2C_ADDR_TMP102         0x49U    /* U5 TMP102AIDRLR (XIAO_3V3 domain, ADD0=XIAO_3V3) */

/* --------------------------------------------------------------------------
 * Fuel Gauge & Sensor Hardware Constants (v14.1 BOM)
 * -------------------------------------------------------------------------- */
#define BASE_RSENSE_MOHM             10U      /* RSENSE: MS061WF100MT5E 10 mOhm +/-1% 1W high-side */
#define BASE_NTC_R25_OHM             10000U   /* NTC1: TDK NTCG163JF103FT1S 10 kOhm +/-1% */
#define BASE_NTC_BETA_25_85          3435U    /* B25/85 = 3435 K +/-1% (matches MAX17260 default TGain/TOff) */

/* Default 1S Li-Ion EZ parameters (override at runtime via CLI `bat init`) */
#define BASE_BAT_DEFAULT_CAP_MAH     1000U
#define BASE_BAT_DEFAULT_ICHGTERM_MA 50U
#define BASE_BAT_DEFAULT_VEMPTY_MV   3300U    /* 3.30 V empty target */
#define BASE_BAT_DEFAULT_VRECOV_MV   3880U    /* 3.88 V recovery voltage */

/* --------------------------------------------------------------------------
 * Hardware Electrical & Thermal Guardrails (design-specification.md v14.1)
 * -------------------------------------------------------------------------- */
#define BASE_BOARD_TEMP_WARN_MC      75000    /* 75.0 C warning */
#define BASE_BOARD_TEMP_MAX_MC       85000    /* 85.0 C absolute board limit (X5R MLCCs C2/C4/C7-C10) */

#define BASE_VBAT_PROT_CUTOFF_MV     2500U    /* U3 S-8261ABRMD Vdl = 2.500 V */
#define BASE_VBAT_FULL_LOAD_MIN_MV   3000U    /* Q2 CSD25402Q3A full-load battery lower bound */
#define BASE_VBAT_PROT_OVP_MV        4275U    /* U3 S-8261ABRMD Vcu = 4.275 V */
#define BASE_VBAT_MAX_SAFE_MV        4350U    /* 1S Li-Ion max safe voltage (< D1 VRWM 4.5 V) */
#define BASE_VBAT_TVS_VRWM_MV        4500U    /* D1 ESD4V5D3BA standoff voltage */

#ifdef __cplusplus
}
#endif
