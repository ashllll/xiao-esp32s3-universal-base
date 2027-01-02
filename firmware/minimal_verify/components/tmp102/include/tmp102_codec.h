/*
 * TI TMP102 Digital Temperature Sensor -- Pure-C Register Codec (Host-Testable)
 * Reference: TI SBOS397I (Revised June 2024), Section 6.3 & 6.5
 *   - I2C word byte order: MSB first (big-endian)
 *   - Resolution: 0.0625 C/LSB (12-bit normal or 13-bit extended mode)
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TMP102_REG_TEMP              0x00U
#define TMP102_REG_CONFIG            0x01U
#define TMP102_REG_TLOW              0x02U
#define TMP102_REG_THIGH             0x03U

/* Config register bitmasks (MSB-first 16-bit register value) */
#define TMP102_CFG_OS_MASK           (1U << 15)
#define TMP102_CFG_RES_SHIFT         13U
#define TMP102_CFG_RES_MASK          (3U << TMP102_CFG_RES_SHIFT) /* RO: always 0b11 on TMP102 */
#define TMP102_CFG_SD_MASK           (1U << 8)
#define TMP102_CFG_CR_SHIFT          6U
#define TMP102_CFG_CR_MASK           (3U << TMP102_CFG_CR_SHIFT)
#define TMP102_CFG_AL_MASK           (1U << 5)
#define TMP102_CFG_EM_MASK           (1U << 4)
#define TMP102_CFG_RESERVED_MASK     0x000FU

typedef struct {
    uint16_t raw_word;
    bool extended_mode;     /* true if bit 0 (EM indicator) == 1 (13-bit mode) */
    int16_t counts;         /* signed counts in 0.0625 C/LSB */
    int32_t temp_c_x10000;  /* exact temperature in 0.0001 C units (no rounding loss) */
    int32_t temp_mc;        /* rounded temperature in millidegrees C (0.001 C) */
} tmp102_reading_t;

typedef enum {
    TMP102_THERMAL_OK = 0,
    TMP102_THERMAL_WARN,    /* >= warn_mc (75 C on v14.1 board) */
    TMP102_THERMAL_CRIT,    /* >= crit_mc (85 C X5R MLCC limit on v14.1 board) */
} tmp102_thermal_level_t;

uint16_t tmp102_unpack_be16(const uint8_t bytes[2]);
void tmp102_pack_be16(uint16_t word, uint8_t out_bytes[2]);

/**
 * Decode a raw 16-bit big-endian Temperature Register word into exact 0.0001 C and mC.
 * Auto-detects 12-bit normal (D0=0) vs 13-bit extended (D0=1) mode per SBOS397I Table 6-8/6-9.
 */
void tmp102_decode_temp_word(uint16_t raw_word, tmp102_reading_t *out);

/**
 * Sanity check Config Register readback: RO resolution bits R1:R0 == 0b11 and reserved D3:0 == 0.
 */
bool tmp102_config_is_valid(uint16_t config_word);

/**
 * Classify board temperature against hardware thermal guardrails.
 */
tmp102_thermal_level_t tmp102_classify_thermal(int32_t temp_mc, int32_t warn_mc, int32_t crit_mc);

#ifdef __cplusplus
}
#endif
