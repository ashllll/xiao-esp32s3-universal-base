#include "tmp102_codec.h"

uint16_t tmp102_unpack_be16(const uint8_t bytes[2])
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

void tmp102_pack_be16(uint16_t word, uint8_t out_bytes[2])
{
    out_bytes[0] = (uint8_t)((word >> 8) & 0xFFU);
    out_bytes[1] = (uint8_t)(word & 0xFFU);
}

void tmp102_decode_temp_word(uint16_t raw_word, tmp102_reading_t *out)
{
    if (out == 0) {
        return;
    }

    bool ext = (raw_word & 0x0001U) != 0U;
    int16_t counts = 0;

    if (ext) {
        /* 13-bit signed two's complement in bits [15:3] */
        uint16_t u13 = (uint16_t)((raw_word >> 3) & 0x1FFFU);
        counts = (u13 & 0x1000U) ? (int16_t)(u13 | 0xE000U) : (int16_t)u13;
    } else {
        /* 12-bit signed two's complement in bits [15:4] */
        uint16_t u12 = (uint16_t)((raw_word >> 4) & 0x0FFFU);
        counts = (u12 & 0x0800U) ? (int16_t)(u12 | 0xF000U) : (int16_t)u12;
    }

    int32_t x10000 = (int32_t)counts * 625;
    int32_t mc = (x10000 >= 0) ? ((x10000 + 5) / 10) : ((x10000 - 5) / 10);

    out->raw_word = raw_word;
    out->extended_mode = ext;
    out->counts = counts;
    out->temp_c_x10000 = x10000;
    out->temp_mc = mc;
}

bool tmp102_config_is_valid(uint16_t config_word)
{
    uint16_t res_bits = (uint16_t)((config_word & TMP102_CFG_RES_MASK) >> TMP102_CFG_RES_SHIFT);
    uint16_t reserved = (uint16_t)(config_word & TMP102_CFG_RESERVED_MASK);
    return (res_bits == 0x3U) && (reserved == 0x0U);
}

tmp102_thermal_level_t tmp102_classify_thermal(int32_t temp_mc, int32_t warn_mc, int32_t crit_mc)
{
    if (temp_mc >= crit_mc) {
        return TMP102_THERMAL_CRIT;
    }
    if (temp_mc >= warn_mc) {
        return TMP102_THERMAL_WARN;
    }
    return TMP102_THERMAL_OK;
}
