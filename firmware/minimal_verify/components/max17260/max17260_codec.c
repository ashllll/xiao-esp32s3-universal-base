#include "max17260_codec.h"

uint16_t max17260_unpack_le16(const uint8_t bytes[2])
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8));
}

void max17260_pack_le16(uint16_t word, uint8_t out_bytes[2])
{
    out_bytes[0] = (uint8_t)(word & 0xFFU);
    out_bytes[1] = (uint8_t)((word >> 8) & 0xFFU);
}

uint32_t max17260_raw_to_uv(uint16_t raw_v)
{
    /* 78.125 uV/LSB = 78125 nV/LSB */
    return (uint32_t)(((uint64_t)raw_v * 78125ULL + 500ULL) / 1000ULL);
}

uint32_t max17260_raw_to_mv(uint16_t raw_v)
{
    /* 78.125 uV/LSB = 5 / 64 mV/LSB */
    return (uint32_t)(((uint32_t)raw_v * 5U + 32U) / 64U);
}

int32_t max17260_raw_to_ua(uint16_t raw_i, uint32_t rsense_mohm)
{
    if (rsense_mohm == 0U) {
        return 0;
    }
    /* 1.5625 uV / (rsense_mohm * 1e-3 Ohm) = 1562.5 / rsense_mohm uA = 15625 / (rsense_mohm * 10) uA */
    int64_t num = (int64_t)(int16_t)raw_i * 15625LL;
    int64_t den = (int64_t)rsense_mohm * 10LL;
    if (num >= 0) {
        return (int32_t)((num + den / 2) / den);
    }
    return (int32_t)((num - den / 2) / den);
}

int32_t max17260_raw_to_ma(uint16_t raw_i, uint32_t rsense_mohm)
{
    int32_t ua = max17260_raw_to_ua(raw_i, rsense_mohm);
    return (ua >= 0) ? ((ua + 500) / 1000) : ((ua - 500) / 1000);
}

uint32_t max17260_raw_to_uah(uint16_t raw_cap, uint32_t rsense_mohm)
{
    if (rsense_mohm == 0U) {
        return 0U;
    }
    /* 5.0 uVh / (rsense_mohm * 1e-3 Ohm) = 5000 / rsense_mohm uAh */
    return (uint32_t)(((uint64_t)raw_cap * 5000ULL + (rsense_mohm / 2U)) / rsense_mohm);
}

uint32_t max17260_raw_to_mah(uint16_t raw_cap, uint32_t rsense_mohm)
{
    uint32_t uah = max17260_raw_to_uah(raw_cap, rsense_mohm);
    return (uah + 500U) / 1000U;
}

uint32_t max17260_raw_to_soc_x100(uint16_t raw_soc)
{
    /* 1/256 % per LSB -> 0.01% units */
    return (uint32_t)(((uint32_t)raw_soc * 100U + 128U) / 256U);
}

int32_t max17260_raw_to_temp_mc(uint16_t raw_temp)
{
    /* Signed 1/256 C per LSB -> millidegrees C */
    int32_t s = (int32_t)(int16_t)raw_temp;
    int32_t num = s * 1000;
    return (num >= 0) ? ((num + 128) / 256) : ((num - 128) / 256);
}

int32_t max17260_raw_to_mw(uint16_t raw_pwr, uint32_t rsense_mohm)
{
    if (rsense_mohm == 0U) {
        return 0;
    }
    /* 8 uV^2 / (rsense_mohm * 1e-3 Ohm) = 8000 / rsense_mohm uW = 8 / rsense_mohm mW */
    int64_t num = (int64_t)(int16_t)raw_pwr * 8LL;
    int64_t den = (int64_t)rsense_mohm;
    if (num >= 0) {
        return (int32_t)((num + den / 2) / den);
    }
    return (int32_t)((num - den / 2) / den);
}

uint32_t max17260_raw_to_seconds(uint16_t raw_time)
{
    /* 5.625 s/LSB = 45 / 8 s/LSB */
    return (uint32_t)(((uint32_t)raw_time * 45U + 4U) / 8U);
}

bool max17260_ez_params_valid_for_rsense(uint32_t design_cap_mah, uint32_t ichg_term_ma,
                                         uint32_t vempty_mv, uint32_t vrecovery_mv,
                                         uint32_t rsense_mohm)
{
    if (rsense_mohm == 0U) {
        return false;
    }
    if (design_cap_mah < MAX17260_CAP_MIN_MAH || design_cap_mah > MAX17260_CAP_MAX_MAH) {
        return false;
    }
    if (ichg_term_ma < MAX17260_ICHG_MIN_MA || ichg_term_ma > MAX17260_ICHG_MAX_MA) {
        return false;
    }
    /* Ensure raw 16-bit register representations do not saturate for the actual RSENSE */
    uint64_t cap_raw = ((uint64_t)design_cap_mah * (uint64_t)rsense_mohm + 2ULL) / 5ULL;
    if (cap_raw == 0ULL || cap_raw > 0xFFFFULL) {
        return false;
    }
    uint64_t curr_raw = ((uint64_t)ichg_term_ma * (uint64_t)rsense_mohm * 16ULL + 12ULL) / 25ULL;
    if (curr_raw == 0ULL || curr_raw > 32767ULL) {
        return false;
    }
    if (vempty_mv < MAX17260_VEMPTY_MIN_MV || vempty_mv > MAX17260_VEMPTY_MAX_MV) {
        return false;
    }
    if (vrecovery_mv < MAX17260_VRECOV_MIN_MV || vrecovery_mv > MAX17260_VRECOV_MAX_MV) {
        return false;
    }
    return vempty_mv < vrecovery_mv;
}

bool max17260_ez_params_valid(uint32_t design_cap_mah, uint32_t ichg_term_ma,
                              uint32_t vempty_mv, uint32_t vrecovery_mv)
{
    return max17260_ez_params_valid_for_rsense(
        design_cap_mah, ichg_term_ma, vempty_mv, vrecovery_mv, 10U);
}

uint16_t max17260_mah_to_cap_raw(uint32_t mah, uint32_t rsense_mohm)
{
    /* raw = mah * rsense_mohm / 5 */
    uint64_t raw = ((uint64_t)mah * (uint64_t)rsense_mohm + 2ULL) / 5ULL;
    if (raw > 0xFFFFULL) {
        return 0xFFFFU;
    }
    return (uint16_t)raw;
}

uint16_t max17260_ma_to_curr_raw(int32_t ma, uint32_t rsense_mohm)
{
    /* raw = ma * rsense_mohm * 10000 / 15625 = ma * rsense_mohm * 16 / 25 */
    int64_t num = (int64_t)ma * (int64_t)rsense_mohm * 16LL;
    int64_t raw = (num >= 0) ? ((num + 12LL) / 25LL) : ((num - 12LL) / 25LL);
    if (raw > 32767LL) {
        raw = 32767LL;
    } else if (raw < -32768LL) {
        raw = -32768LL;
    }
    return (uint16_t)(int16_t)raw;
}

uint16_t max17260_encode_vempty(uint32_t vempty_mv, uint32_t vrecovery_mv)
{
    /* VE: D15:D7 (9-bit, 10 mV/LSB, max 5110 mV); VR: D6:D0 (7-bit, 40 mV/LSB, max 5080 mV) */
    uint32_t ve = (vempty_mv + 5U) / 10U;
    if (ve > 0x1FFU) {
        ve = 0x1FFU;
    }
    uint32_t vr = (vrecovery_mv + 20U) / 40U;
    if (vr > 0x7FU) {
        vr = 0x7FU;
    }
    return (uint16_t)((ve << 7) | vr);
}

void max17260_decode_vempty(uint16_t raw, uint32_t *out_vempty_mv, uint32_t *out_vrecovery_mv)
{
    if (out_vempty_mv != 0) {
        *out_vempty_mv = (uint32_t)((raw >> 7) & 0x1FFU) * 10U;
    }
    if (out_vrecovery_mv != 0) {
        *out_vrecovery_mv = (uint32_t)(raw & 0x7FU) * 40U;
    }
}

uint16_t max17260_build_model_cfg(uint16_t existing_model_cfg, bool r100_ntc, bool vchg_high, uint8_t model_id)
{
    uint16_t val = (uint16_t)(existing_model_cfg & MAX17260_MODELCFG_CSEL_MASK);
    val |= MAX17260_MODELCFG_REFRESH;
    if (r100_ntc) {
        val |= MAX17260_MODELCFG_R100;
    }
    if (vchg_high) {
        val |= MAX17260_MODELCFG_VCHG;
    }
    val |= (uint16_t)(((uint16_t)model_id << MAX17260_MODELCFG_ID_SHIFT) & MAX17260_MODELCFG_ID_MASK);
    return val;
}

uint16_t max17260_config_select_temp_source(uint16_t existing_cfg, bool use_external_ntc)
{
    uint16_t cfg = existing_cfg;
    cfg |= (uint16_t)MAX17260_CFG_TEN_MASK;
    cfg &= (uint16_t)(0xFFFFU ^ (MAX17260_CFG_TEX_MASK | MAX17260_CFG_RESERVED_MASK));
    if (use_external_ntc) {
        cfg |= (uint16_t)(MAX17260_CFG_TSEL_MASK | MAX17260_CFG_ETHRM_MASK);
    } else {
        cfg &= (uint16_t)(0xFFFFU ^ MAX17260_CFG_TSEL_MASK);
    }
    return cfg;
}

max17260_vbat_band_t max17260_classify_vbat(uint32_t vbat_mv)
{
    if (vbat_mv < 2500U) {
        return MAX17260_VBAT_UNDERVOLT;
    }
    if (vbat_mv < 3000U) {
        return MAX17260_VBAT_LOW_TRANSITION;
    }
    if (vbat_mv <= 4275U) {
        return MAX17260_VBAT_NORMAL;
    }
    if (vbat_mv <= 4350U) {
        return MAX17260_VBAT_HIGH_WARN;
    }
    return MAX17260_VBAT_OVERVOLT_CRIT;
}
