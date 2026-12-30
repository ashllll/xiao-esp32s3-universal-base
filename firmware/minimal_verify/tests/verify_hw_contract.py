#!/usr/bin/env python3
"""Cross-verify firmware pin/address contract against hardware v14.1-pin-net-contract.json."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[3]
CONTRACT_PATH = REPO_ROOT / "hardware" / "XIAO-UNIVERSAL-BASE" / "design" / "v14.1-pin-net-contract.json"
HEADER_PATH = REPO_ROOT / "firmware" / "minimal_verify" / "components" / "base_board" / "include" / "base_v14_1_pins.h"

# Authoritative Seeed XIAO ESP32-S3 header pinout (verified via hw-docs xiao-esp32-s3-pinout.md)
XIAO_S3_NET_TO_GPIO = {
    "D0": 1,
    "D1": 2,
    "D2": 3,
    "D3": 4,
    "D4_SDA": 5,
    "D5_SCL": 6,
    "D6_TX": 43,
    "D7_RX": 44,
    "D8_SCK": 7,
    "D9_MISO": 8,
    "D10_MOSI": 9,
}

MACRO_RE = re.compile(r"^\s*#define\s+(BASE_[A-Z0-9_]+)\s+([^\s/*]+)", re.MULTILINE)


def parse_header_ints(header_text: str) -> dict[str, int]:
    raw_macros: dict[str, str] = {}
    for m in MACRO_RE.finditer(header_text):
        raw_macros[m.group(1)] = m.group(2)

    resolved: dict[str, int] = {}

    def resolve(name: str, depth: int = 0) -> int | None:
        if depth > 8 or name not in raw_macros:
            return None
        val = raw_macros[name]
        if val.startswith('"'):
            return None
        if val in raw_macros:
            return resolve(val, depth + 1)
        cleaned = re.sub(r"[uUlL]+$", "", val)
        try:
            return int(cleaned, 0)
        except ValueError:
            return None

    for k in raw_macros:
        v = resolve(k)
        if v is not None:
            resolved[k] = v
    return resolved


def main() -> int:
    contract = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
    comps = contract["components"]
    macros = parse_header_ints(HEADER_PATH.read_text(encoding="utf-8"))

    errors: list[str] = []

    def check(cond: bool, msg: str) -> None:
        if not cond:
            errors.append(msg)

    # 0. Verify contract component count matches v14.1 frozen BOM (64 components)
    check(len(comps) == 64, f"Expected 64 components in v14.1 contract, got {len(comps)}")

    # 1. Verify J_XIAO_L and J_XIAO_R nets match BASE_PIN_* GPIOs
    xiao_l = comps["J_XIAO_L"]["pins"]
    xiao_r = comps["J_XIAO_R"]["pins"]
    expected_xiao_l = {"1": "D0", "2": "D1", "3": "D2", "4": "D3", "5": "D4_SDA", "6": "D5_SCL", "7": "D6_TX"}
    expected_xiao_r = {"1": "5V", "2": "GND", "3": "XIAO_3V3", "4": "D10_MOSI", "5": "D9_MISO", "6": "D8_SCK", "7": "D7_RX"}
    check(xiao_l == expected_xiao_l, f"J_XIAO_L mismatch: {xiao_l}")
    check(xiao_r == expected_xiao_r, f"J_XIAO_R mismatch: {xiao_r}")

    for net, gpio in XIAO_S3_NET_TO_GPIO.items():
        macro_name = f"BASE_PIN_{net}"
        check(macros.get(macro_name) == gpio, f"{macro_name} expected GPIO{gpio}, got {macros.get(macro_name)}")

    # 2. Verify U5 TMP102 (0x49 @ XIAO_3V3, ADD0=XIAO_3V3)
    u5 = comps["U5"]
    check(u5["mpn"] == "TMP102AIDRLR", f"U5 MPN mismatch: {u5['mpn']}")
    check(u5["pins"]["1"] == "D5_SCL", f"U5.1 SCL mismatch: {u5['pins']['1']}")
    check(u5["pins"]["6"] == "D4_SDA", f"U5.6 SDA mismatch: {u5['pins']['6']}")
    check(u5["pins"]["5"] == "XIAO_3V3", f"U5.5 V+ mismatch: {u5['pins']['5']}")
    check(u5["pins"]["4"] == "XIAO_3V3", f"U5.4 ADD0 mismatch: {u5['pins']['4']}")
    check(macros.get("BASE_I2C_ADDR_TMP102") == 0x49, "BASE_I2C_ADDR_TMP102 must be 0x49 when ADD0=V+")

    # 3. Verify U2 MAX17260 (0x36 @ VBAT_CELL, high-side RSENSE, 10k NTC1 on MAX_TH)
    u2 = comps["U2"]
    check(u2["mpn"] == "MAX17260SETD+", f"U2 MPN mismatch: {u2['mpn']}")
    check(u2["pins"]["6"] == "VBAT_CELL" and u2["pins"]["7"] == "VBAT_CELL", f"U2 BATT/CSN must be VBAT_CELL: {u2['pins']}")
    check(u2["pins"]["10"] == "VBAT_RAW", f"U2.10 CSPH must be VBAT_RAW: {u2['pins']['10']}")
    check(u2["pins"]["11"] == "MAX_REG", f"U2.11 REG must be MAX_REG: {u2['pins']['11']}")
    check(u2["pins"]["12"] == "GND", f"U2.12 CSPL must be GND for high-side sensing: {u2['pins']['12']}")
    check(u2["pins"]["1"] == "MAX_TH", f"U2.1 TH must be MAX_TH: {u2['pins']['1']}")
    check(u2["pins"]["13"] == "D4_SDA" and u2["pins"]["14"] == "D5_SCL", f"U2 I2C pins mismatch: {u2['pins']}")
    check(macros.get("BASE_I2C_ADDR_MAX17260") == 0x36, "BASE_I2C_ADDR_MAX17260 must be 0x36")

    c_reg = comps["C_REG"]
    check(c_reg["mpn"] == "GRM188R71C474KA88D", f"C_REG MPN mismatch: {c_reg['mpn']}")
    check(set(c_reg["pins"].values()) == {"MAX_REG", "GND"}, f"C_REG nets mismatch: {c_reg['pins']}")

    q2 = comps["Q2"]
    check(q2["mpn"] == "CSD25402Q3A", f"Q2 MPN mismatch: {q2['mpn']}")
    check(q2["pins"]["4"] == "5V", f"Q2.4 gate must be 5V to block USB backfeed: {q2['pins']}")

    rsense = comps["RSENSE"]
    check(rsense["mpn"] == "MS061WF100MT5E", f"RSENSE MPN mismatch: {rsense['mpn']}")
    check(set(rsense["pins"].values()) == {"VBAT_CELL", "VBAT_RAW"}, f"RSENSE nets mismatch: {rsense['pins']}")
    check(macros.get("BASE_RSENSE_MOHM") == 10, "BASE_RSENSE_MOHM must be 10")

    ntc1 = comps["NTC1"]
    check(ntc1["mpn"] == "NTCG163JF103FT1S", f"NTC1 MPN mismatch: {ntc1['mpn']}")
    check(ntc1["pins"]["1"] == "MAX_TH" and ntc1["pins"]["2"] == "GND", f"NTC1 nets mismatch: {ntc1['pins']}")
    check(macros.get("BASE_NTC_R25_OHM") == 10000 and macros.get("BASE_NTC_BETA_25_85") == 3435, "NTC1 constants mismatch")

    # 4. Verify I2C pullups on XIAO_3V3 and Qwiic header order on J_I2C1..4
    check(set(comps["R1"]["pins"].values()) == {"XIAO_3V3", "D4_SDA"}, f"R1 pullup mismatch: {comps['R1']['pins']}")
    check(set(comps["R2"]["pins"].values()) == {"XIAO_3V3", "D5_SCL"}, f"R2 pullup mismatch: {comps['R2']['pins']}")
    for hdr in ("J_I2C1", "J_I2C2", "J_I2C3", "J_I2C4"):
        check(
            comps[hdr]["pins"] == {"1": "GND", "2": "EXT_3V3", "3": "D4_SDA", "4": "D5_SCL"},
            f"{hdr} pinout mismatch: {comps[hdr]['pins']}",
        )

    # 5. Verify D3 shared between J_ANALOG.6 and J_SPI.6, plus J_UART & J_SPI nets
    check(comps["J_ANALOG"]["pins"]["6"] == "D3" and comps["J_SPI"]["pins"]["6"] == "D3", "D3 sharing mismatch")
    check(macros.get("BASE_SPI_CS_GPIO") == macros.get("BASE_PIN_D3"), "BASE_SPI_CS_GPIO must alias BASE_PIN_D3")
    check(comps["J_UART"]["pins"]["3"] == "D6_TX" and comps["J_UART"]["pins"]["4"] == "D7_RX", "J_UART pins mismatch")
    check(
        comps["J_DEBUG_B"]["pins"]["4"] == "D6_TX" and comps["J_DEBUG_B"]["pins"]["5"] == "D7_RX",
        "J_DEBUG_B UART pins mismatch",
    )

    if errors:
        print("HARDWARE CONTRACT VERIFICATION FAILED:", file=sys.stderr)
        for e in errors:
            print(f"  - {e}", file=sys.stderr)
        return 1

    print("HARDWARE CONTRACT VERIFICATION PASSED (64-comp v14.1-pin-net-contract.json <-> base_v14_1_pins.h)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
