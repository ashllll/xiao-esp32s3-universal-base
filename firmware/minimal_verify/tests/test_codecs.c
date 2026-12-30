/*
 * Host Unit & Property Tests for TMP102 and MAX17260 Pure-C Codecs
 * Verifies exact datasheet golden vectors + boundary/randomized invariants.
 */
#include <assert.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "base_v14_1_pins.h"
#include "max17260_codec.h"
#include "tmp102_codec.h"

static void test_tmp102_golden_table_6_2_and_6_3(void)
{
    /* TI SBOS397I Table 6-2: 12-bit normal mode (D0 == 0) */
    static const struct {
        uint16_t raw_word;
        int32_t expected_x10000;
        int32_t expected_mc;
    } cases_12bit[] = {
        { 0x7FF0U,  1279375,  127938 }, /* +127.9375 C */
        { 0x6400U,  1000000,  100000 }, /* +100.0 C */
        { 0x5000U,   800000,   80000 }, /* +80.0 C */
        { 0x4B00U,   750000,   75000 }, /* +75.0 C */
        { 0x3200U,   500000,   50000 }, /* +50.0 C */
        { 0x1900U,   250000,   25000 }, /* +25.0 C */
        { 0x0040U,     2500,     250 }, /* +0.25 C */
        { 0x0000U,        0,       0 }, /*  0.0 C */
        { 0xFFC0U,    -2500,    -250 }, /* -0.25 C */
        { 0xE700U,  -250000,  -25000 }, /* -25.0 C */
        { 0xC900U,  -550000,  -55000 }, /* -55.0 C */
        { 0x8000U, -1280000, -128000 }, /* -128.0 C (min 12-bit signed) */
    };

    for (size_t i = 0; i < sizeof(cases_12bit) / sizeof(cases_12bit[0]); ++i) {
        tmp102_reading_t r = {0};
        tmp102_decode_temp_word(cases_12bit[i].raw_word, &r);
        assert(!r.extended_mode);
        assert(r.temp_c_x10000 == cases_12bit[i].expected_x10000);
        assert(r.temp_mc == cases_12bit[i].expected_mc);
    }

    /* TI SBOS397I Table 6-3: 13-bit extended mode (D0 == 1) */
    static const struct {
        uint16_t raw_word;
        int32_t expected_x10000;
    } cases_13bit[] = {
        { (uint16_t)((0x0960U << 3) | 1U),  1500000 }, /* +150.0 C */
        { (uint16_t)((0x0800U << 3) | 1U),  1280000 }, /* +128.0 C */
        { (uint16_t)((0x07FFU << 3) | 1U),  1279375 }, /* +127.9375 C */
        { (uint16_t)((0x0190U << 3) | 1U),   250000 }, /* +25.0 C */
        { (uint16_t)((0x1FFCU << 3) | 1U),    -2500 }, /* -0.25 C */
        { (uint16_t)((0x1E70U << 3) | 1U),  -250000 }, /* -25.0 C */
        { (uint16_t)((0x1C90U << 3) | 1U),  -550000 }, /* -55.0 C */
    };

    for (size_t i = 0; i < sizeof(cases_13bit) / sizeof(cases_13bit[0]); ++i) {
        tmp102_reading_t r = {0};
        tmp102_decode_temp_word(cases_13bit[i].raw_word, &r);
        assert(r.extended_mode);
        assert(r.temp_c_x10000 == cases_13bit[i].expected_x10000);
    }

    /* Big-endian wire pack/unpack */
    uint8_t wire[2] = {0};
    tmp102_pack_be16(0x60A0U, wire);
    assert(wire[0] == 0x60U && wire[1] == 0xA0U);
    assert(tmp102_unpack_be16(wire) == 0x60A0U);

    /* Config sanity checks */
    assert(tmp102_config_is_valid(0x60A0U));  /* Power-up default */
    assert(!tmp102_config_is_valid(0x0000U)); /* R1:R0 != 11 */
    assert(!tmp102_config_is_valid(0xFFFFU)); /* Reserved low nibble != 0 */

    /* Thermal classification matching v14.1 board spec (75C warn, 85C X5R limit) */
    assert(tmp102_classify_thermal(25000, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC) == TMP102_THERMAL_OK);
    assert(tmp102_classify_thermal(74999, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC) == TMP102_THERMAL_OK);
    assert(tmp102_classify_thermal(75000, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC) == TMP102_THERMAL_WARN);
    assert(tmp102_classify_thermal(84999, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC) == TMP102_THERMAL_WARN);
    assert(tmp102_classify_thermal(85000, BASE_BOARD_TEMP_WARN_MC, BASE_BOARD_TEMP_MAX_MC) == TMP102_THERMAL_CRIT);
}

static void test_max17260_golden_and_invariants(void)
{
    /* Little-endian wire pack/unpack (LSB first!) */
    uint8_t wire[2] = {0};
    max17260_pack_le16(0xA561U, wire);
    assert(wire[0] == 0x61U && wire[1] == 0xA5U);
    assert(max17260_unpack_le16(wire) == 0xA561U);

    /* Voltage: 78.125 uV/LSB -> 51200 (0xC800) == 4.000000 V exact */
    assert(max17260_raw_to_uv(0x0000U) == 0U);
    assert(max17260_raw_to_uv(0xC800U) == 4000000U);
    assert(max17260_raw_to_mv(0xC800U) == 4000U);
    assert(max17260_raw_to_mv(0xFFFFU) == 5120U);

    /* Current on 10 mOhm: 156.25 uA/LSB. Datasheet p.16: 0x0640 = 250 mA */
    assert(max17260_raw_to_ua(0x0640U, 10U) == 250000);
    assert(max17260_raw_to_ma(0x0640U, 10U) == 250);
    assert(max17260_ma_to_curr_raw(250, 10U) == 0x0640U);
    /* Negative (discharging) current: -250 mA = -1600 = 0xF9C0 */
    assert(max17260_raw_to_ua(0xF9C0U, 10U) == -250000);
    assert(max17260_raw_to_ma(0xF9C0U, 10U) == -250);
    assert(max17260_ma_to_curr_raw(-250, 10U) == 0xF9C0U);
    /* Full-scale extremes on 10 mOhm: -32768 * 156.25 uA = -5120000 uA = -5120 mA */
    assert(max17260_raw_to_ua(0x8000U, 10U) == -5120000);
    assert(max17260_raw_to_ma(0x8000U, 10U) == -5120);
    /* Zero rsense guard */
    assert(max17260_raw_to_ua(0x0640U, 0U) == 0);
    assert(max17260_raw_to_uah(0x0BB8U, 0U) == 0U);

    /* Capacity on 10 mOhm: 0.5 mAh/LSB. Datasheet p.15: 0x0BB8 (3000) = 1500 mAh */
    assert(max17260_raw_to_uah(0x0BB8U, 10U) == 1500000U);
    assert(max17260_raw_to_mah(0x0BB8U, 10U) == 1500U);
    assert(max17260_mah_to_cap_raw(1500U, 10U) == 0x0BB8U);
    assert(max17260_mah_to_cap_raw(1000U, 10U) == 0x07D0U);

    /* SOC: 1/256 % per LSB -> 0x6400 = 100.00%, 0x3280 = 50.50% */
    assert(max17260_raw_to_soc_x100(0x6400U) == 10000U);
    assert(max17260_raw_to_soc_x100(0x3280U) == 5050U);

    /* Temperature: signed 1/256 C per LSB */
    assert(max17260_raw_to_temp_mc(0x1900U) == 25000);   /* +25.0 C */
    assert(max17260_raw_to_temp_mc(0x1980U) == 25500);   /* +25.5 C */
    assert(max17260_raw_to_temp_mc(0xE700U) == -25000);  /* -25.0 C */
    assert(max17260_raw_to_temp_mc(0xFF80U) == -500);    /* -0.5 C */

    /* Power on 10 mOhm: 0.8 mW/LSB -> 1000 raw = 800 mW, -1000 raw = -800 mW */
    assert(max17260_raw_to_mw(1000U, 10U) == 800);
    assert(max17260_raw_to_mw((uint16_t)(-1000), 10U) == -800);

    /* Time: 5.625 s/LSB -> 8 raw = 45 s exact */
    assert(max17260_raw_to_seconds(8U) == 45U);

    /* VEmpty (0x3A): Datasheet p.15 default 3.30V / 3.88V == 0xA561 exact! */
    assert(max17260_encode_vempty(3300U, 3880U) == 0xA561U);
    uint32_t ve = 0, vr = 0;
    max17260_decode_vempty(0xA561U, &ve, &vr);
    assert(ve == 3300U && vr == 3880U);

    /* ModelCfg (0xDB): MUST preserve CSEL (bit 2) and zero reserved bits */
    uint16_t mc_hi = max17260_build_model_cfg(0x0004U, false, false, 0U);
    assert(mc_hi == 0x8004U); /* Refresh=1, R100=0, VChg=0, ModelID=0, CSEL=1 preserved */
    uint16_t mc_lo = max17260_build_model_cfg(0x0000U, false, false, 0U);
    assert(mc_lo == 0x8000U); /* CSEL=0 preserved */
    uint16_t mc_dirty = max17260_build_model_cfg(0xFFFFU, true, true, 6U);
    assert(mc_dirty == (uint16_t)(0x8000U | 0x2000U | 0x0400U | 0x0060U | 0x0004U));

    /* Config (0x1D): enable external NTC1 from default 0x2210, and always clear reserved bit D5 */
    uint16_t cfg_ntc = max17260_config_select_temp_source(0x2210U, true);
    assert((cfg_ntc & MAX17260_CFG_TSEL_MASK) != 0U);
    assert((cfg_ntc & MAX17260_CFG_TEN_MASK) != 0U);
    assert((cfg_ntc & MAX17260_CFG_ETHRM_MASK) != 0U);
    assert((cfg_ntc & MAX17260_CFG_TEX_MASK) == 0U);
    assert((cfg_ntc & MAX17260_CFG_RESERVED_MASK) == 0U);
    assert(cfg_ntc == 0xA210U);
    uint16_t cfg_dirty = max17260_config_select_temp_source(0xFFFFU, true);
    assert((cfg_dirty & MAX17260_CFG_RESERVED_MASK) == 0U);
    assert((cfg_dirty & MAX17260_CFG_TEX_MASK) == 0U);

    /* EZ parameter validation guardrails (including RSENSE-dependent register overflow checks) */
    assert(max17260_ez_params_valid(1000U, 50U, 3300U, 3880U));
    assert(max17260_ez_params_valid(MAX17260_CAP_MIN_MAH, MAX17260_ICHG_MIN_MA,
                                    MAX17260_VEMPTY_MIN_MV, MAX17260_VRECOV_MIN_MV));
    assert(max17260_ez_params_valid(MAX17260_CAP_MAX_MAH, MAX17260_ICHG_MAX_MA,
                                    MAX17260_VEMPTY_MAX_MV, MAX17260_VRECOV_MAX_MV));
    assert(!max17260_ez_params_valid(0U, 50U, 3300U, 3880U));       /* zero cap */
    assert(!max17260_ez_params_valid(9U, 50U, 3300U, 3880U));       /* below min cap */
    assert(!max17260_ez_params_valid(32001U, 50U, 3300U, 3880U));   /* above max cap */
    assert(!max17260_ez_params_valid(1000U, 0U, 3300U, 3880U));     /* zero ichg */
    assert(!max17260_ez_params_valid(1000U, 5001U, 3300U, 3880U));  /* above max ichg */
    assert(!max17260_ez_params_valid(1000U, 50U, 2499U, 3880U));    /* vempty < 2500 mV */
    assert(!max17260_ez_params_valid(1000U, 50U, 3801U, 3880U));    /* vempty > 3800 mV */
    assert(!max17260_ez_params_valid(1000U, 50U, 3500U, 3500U));    /* vempty == vrecovery */
    assert(!max17260_ez_params_valid(1000U, 50U, 3600U, 3500U));    /* vempty > vrecovery */
    assert(!max17260_ez_params_valid_for_rsense(1000U, 50U, 3300U, 3880U, 0U));    /* zero RSENSE */
    assert(max17260_ez_params_valid_for_rsense(6553U, 1023U, 3300U, 3880U, 50U));  /* fits 50 mOhm */
    assert(!max17260_ez_params_valid_for_rsense(6554U, 50U, 3300U, 3880U, 50U));   /* DesignCap overflows 16-bit at 50 mOhm */
    assert(!max17260_ez_params_valid_for_rsense(1000U, 1025U, 3300U, 3880U, 50U)); /* IChgTerm overflows 16-bit at 50 mOhm */

    /* VBAT hardware bands (v14.1 design-specification.md) */
    assert(max17260_classify_vbat(2499U) == MAX17260_VBAT_UNDERVOLT);
    assert(max17260_classify_vbat(2500U) == MAX17260_VBAT_LOW_TRANSITION);
    assert(max17260_classify_vbat(2999U) == MAX17260_VBAT_LOW_TRANSITION);
    assert(max17260_classify_vbat(3000U) == MAX17260_VBAT_NORMAL);
    assert(max17260_classify_vbat(4200U) == MAX17260_VBAT_NORMAL);
    assert(max17260_classify_vbat(4275U) == MAX17260_VBAT_NORMAL);
    assert(max17260_classify_vbat(4276U) == MAX17260_VBAT_HIGH_WARN);
    assert(max17260_classify_vbat(4350U) == MAX17260_VBAT_HIGH_WARN);
    assert(max17260_classify_vbat(4351U) == MAX17260_VBAT_OVERVOLT_CRIT);
}

static void test_randomized_monotonic_and_roundtrip_invariants(void)
{
    /* Property 1a: TMP102 12-bit monotonicity across entire signed 12-bit space [-2048..2047] */
    int32_t prev = INT32_MIN;
    for (int c = -2048; c <= 2047; ++c) {
        uint16_t raw = (uint16_t)(((uint16_t)c & 0x0FFFU) << 4);
        tmp102_reading_t r = {0};
        tmp102_decode_temp_word(raw, &r);
        assert(!r.extended_mode);
        assert(r.counts == c);
        assert(r.temp_c_x10000 > prev);
        prev = r.temp_c_x10000;
    }

    /* Property 1b: TMP102 13-bit extended mode monotonicity across entire signed 13-bit space [-4096..4095] */
    prev = INT32_MIN;
    for (int c = -4096; c <= 4095; ++c) {
        uint16_t raw = (uint16_t)((((uint16_t)c & 0x1FFFU) << 3) | 1U);
        tmp102_reading_t r = {0};
        tmp102_decode_temp_word(raw, &r);
        assert(r.extended_mode);
        assert(r.counts == c);
        assert(r.temp_c_x10000 > prev);
        prev = r.temp_c_x10000;
    }

    /* Property 2: MAX17260 capacity encode/decode round-trip within <= 1 mAh across 0..32000 mAh */
    for (uint32_t mah = 0; mah <= 32000U; mah += 17U) {
        uint16_t raw = max17260_mah_to_cap_raw(mah, BASE_RSENSE_MOHM);
        uint32_t decoded = max17260_raw_to_mah(raw, BASE_RSENSE_MOHM);
        assert(decoded == mah); /* 0.5 mAh resolution -> exact integer mAh roundtrip! */
    }

    /* Property 3: MAX17260 current encode/decode round-trip within <= 1 mA across -5000..+5000 mA */
    for (int32_t ma = -5000; ma <= 5000; ma += 13) {
        uint16_t raw = max17260_ma_to_curr_raw(ma, BASE_RSENSE_MOHM);
        int32_t decoded = max17260_raw_to_ma(raw, BASE_RSENSE_MOHM);
        assert(abs((int)(decoded - ma)) <= 1);
    }

    /* Property 4: MAX17260 voltage monotonicity across all 65536 raw codes */
    uint32_t prev_uv = 0;
    for (uint32_t raw = 0; raw <= 0xFFFFU; ++raw) {
        uint32_t uv = max17260_raw_to_uv((uint16_t)raw);
        assert(uv >= prev_uv);
        prev_uv = uv;
    }

    /* Property 5: MAX17260 VEmpty encode/decode quantization bounds (<=5 mV VE, <=20 mV VR) */
    for (uint32_t ve_in = 2500U; ve_in <= 3800U; ve_in += 13U) {
        for (uint32_t vr_in = 3000U; vr_in <= 4200U; vr_in += 37U) {
            uint16_t raw = max17260_encode_vempty(ve_in, vr_in);
            uint32_t ve_out = 0U, vr_out = 0U;
            max17260_decode_vempty(raw, &ve_out, &vr_out);
            assert(abs((int)ve_out - (int)ve_in) <= 5);
            assert(abs((int)vr_out - (int)vr_in) <= 20);
        }
    }
}

int main(void)
{
    test_tmp102_golden_table_6_2_and_6_3();
    test_max17260_golden_and_invariants();
    test_randomized_monotonic_and_roundtrip_invariants();
    printf("ALL HOST CODEC TESTS PASSED (TMP102 + MAX17260 + property invariants)\n");
    return 0;
}
