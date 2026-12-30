/*
 * ADI/Maxim MAX17260 ModelGauge m5 EZ Fuel Gauge -- Pure-C Codec (Host-Testable)
 * Reference: Analog Devices 19-100249 Rev 2 (July 2024) & UG6595
 *   - 7-bit I2C address: 0x36 (8-bit 0x6C/0x6D)
 *   - I2C word byte order: LSB first (little-endian)
 *   - Board v14.1: High-side RSENSE = 10 mOhm, NTC1 = 10 kOhm B3435
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Register addresses (Table 17, 19-100249 Rev 2 p.25) */
#define MAX17260_REG_STATUS          0x00U
#define MAX17260_REG_REPCAP          0x05U
#define MAX17260_REG_REPSOC          0x06U
#define MAX17260_REG_TEMP            0x08U
#define MAX17260_REG_VCELL           0x09U
#define MAX17260_REG_CURRENT         0x0AU
#define MAX17260_REG_AVGCURRENT      0x0BU
#define MAX17260_REG_FULLCAPREP      0x10U
#define MAX17260_REG_TTE             0x11U
#define MAX17260_REG_AVGTA           0x16U
#define MAX17260_REG_CYCLES          0x17U
#define MAX17260_REG_DESIGNCAP       0x18U
#define MAX17260_REG_AVGVCELL        0x19U
#define MAX17260_REG_CONFIG          0x1DU
#define MAX17260_REG_ICHGTERM        0x1EU
#define MAX17260_REG_TTF             0x20U
#define MAX17260_REG_DEVNAME         0x21U
#define MAX17260_REG_DIETEMP         0x34U
#define MAX17260_REG_VEMPTY          0x3AU
#define MAX17260_REG_FSTAT           0x3DU
#define MAX17260_REG_SOFTWAKEUP      0x60U
#define MAX17260_REG_POWER           0xB1U
#define MAX17260_REG_AVGPOWER        0xB3U
#define MAX17260_REG_HIBCFG          0xBAU
#define MAX17260_REG_CONFIG2         0xBBU
#define MAX17260_REG_MODELCFG        0xDBU

/* Key bitmasks */
#define MAX17260_STATUS_POR_MASK     (1U << 1)
#define MAX17260_STATUS_BST_MASK     (1U << 3)
#define MAX17260_STATUS_DSOCI_MASK   (1U << 7)

#define MAX17260_FSTAT_DNR_MASK      (1U << 0)

#define MAX17260_CFG_TSEL_MASK       (1U << 15) /* 1 = external NTC thermistor, 0 = die temp */
#define MAX17260_CFG_TEN_MASK        (1U << 9)  /* 1 = enable temperature channel */
#define MAX17260_CFG_TEX_MASK        (1U << 8)  /* 0 = use IC's own measurement */
#define MAX17260_CFG_RESERVED_MASK   (1U << 5)  /* Must be written 0 per Datasheet Table 5 */
#define MAX17260_CFG_ETHRM_MASK      (1U << 4)  /* 1 = enable TH pin measurement */

#define MAX17260_MODELCFG_REFRESH    (1U << 15)
#define MAX17260_MODELCFG_R100       (1U << 13) /* 0 = 10 kOhm NTC, 1 = 100 kOhm NTC */
#define MAX17260_MODELCFG_VCHG       (1U << 10) /* 0 = 4.2V charge, 1 = >4.25V charge */
#define MAX17260_MODELCFG_ID_SHIFT   4U
#define MAX17260_MODELCFG_ID_MASK    (0xFU << MAX17260_MODELCFG_ID_SHIFT)
#define MAX17260_MODELCFG_CSEL_MASK  (1U << 2)  /* Auto-detected hi-side/lo-side sense; MUST preserve */

typedef enum {
    MAX17260_VBAT_UNDERVOLT = 0, /* < 2500 mV (below S-8261 Vdl) */
    MAX17260_VBAT_LOW_TRANSITION,/* 2500..2999 mV (below Q2 full-load 3.0 V bound) */
    MAX17260_VBAT_NORMAL,        /* 3000..4275 mV (nominal 1S Li-Ion range) */
    MAX17260_VBAT_HIGH_WARN,     /* 4276..4350 mV (above S-8261 Vcu 4.275 V) */
    MAX17260_VBAT_OVERVOLT_CRIT, /* > 4350 mV (exceeds 1S safe limit / approaching D1 4.5 V) */
} max17260_vbat_band_t;

uint16_t max17260_unpack_le16(const uint8_t bytes[2]);
void max17260_pack_le16(uint16_t word, uint8_t out_bytes[2]);

/* Standard register decoding (Table 2, 19-100249 Rev 2 p.15) */
uint32_t max17260_raw_to_uv(uint16_t raw_v);
uint32_t max17260_raw_to_mv(uint16_t raw_v);
int32_t max17260_raw_to_ua(uint16_t raw_i, uint32_t rsense_mohm);
int32_t max17260_raw_to_ma(uint16_t raw_i, uint32_t rsense_mohm);
uint32_t max17260_raw_to_uah(uint16_t raw_cap, uint32_t rsense_mohm);
uint32_t max17260_raw_to_mah(uint16_t raw_cap, uint32_t rsense_mohm);
uint32_t max17260_raw_to_soc_x100(uint16_t raw_soc);
int32_t max17260_raw_to_temp_mc(uint16_t raw_temp);
int32_t max17260_raw_to_mw(uint16_t raw_pwr, uint32_t rsense_mohm);
uint32_t max17260_raw_to_seconds(uint16_t raw_time);

/* EZ configuration parameter validation bounds */
#define MAX17260_CAP_MIN_MAH         10U
#define MAX17260_CAP_MAX_MAH         32000U
#define MAX17260_ICHG_MIN_MA         1U
#define MAX17260_ICHG_MAX_MA         5000U
#define MAX17260_VEMPTY_MIN_MV       2500U
#define MAX17260_VEMPTY_MAX_MV       3800U
#define MAX17260_VRECOV_MIN_MV       2600U
#define MAX17260_VRECOV_MAX_MV       4200U

bool max17260_ez_params_valid_for_rsense(uint32_t design_cap_mah, uint32_t ichg_term_ma,
                                         uint32_t vempty_mv, uint32_t vrecovery_mv,
                                         uint32_t rsense_mohm);

bool max17260_ez_params_valid(uint32_t design_cap_mah, uint32_t ichg_term_ma,
                              uint32_t vempty_mv, uint32_t vrecovery_mv);

/* EZ configuration register encoding */
uint16_t max17260_mah_to_cap_raw(uint32_t mah, uint32_t rsense_mohm);
uint16_t max17260_ma_to_curr_raw(int32_t ma, uint32_t rsense_mohm);
uint16_t max17260_encode_vempty(uint32_t vempty_mv, uint32_t vrecovery_mv);
void max17260_decode_vempty(uint16_t raw, uint32_t *out_vempty_mv, uint32_t *out_vrecovery_mv);

/**
 * Build ModelCfg (0xDB) write value while strictly preserving auto-detected CSEL bit (D2)
 * and zeroing reserved bits per Datasheet Table 4.
 */
uint16_t max17260_build_model_cfg(uint16_t existing_model_cfg, bool r100_ntc, bool vchg_high, uint8_t model_id);

/**
 * Update Config (0x1D) to select external thermistor (NTC1) or internal die sensor for Temp (0x08).
 */
uint16_t max17260_config_select_temp_source(uint16_t existing_cfg, bool use_external_ntc);

max17260_vbat_band_t max17260_classify_vbat(uint32_t vbat_mv);

#ifdef __cplusplus
}
#endif
