#!/usr/bin/env python3
"""Step 3 & 4 for XIAO-BASE-V14.1:
1. Copy clean v14_backup PCB into work-project and run headless ECO importChanges(undefined, true) + save.
2. Apply offline PCB cleanup: align MAX_TH/MAX_REG lines/vias, update V14.1 silkscreen, reposition displaced
   SMD RefDes labels, and fix micro-endpoint stubs & L3 5V turn.
3. Run cold-reopen cli_bridge.py --drc, full manufacturing & 2D/3D render export, SMT-only CPL generation,
   and epru_reader / route_score / gerber_gate --strict-dfm verification.
"""
import json
import pathlib
import shutil
import subprocess
import sys
import zipfile
from xml.sax.saxutils import escape as xml_esc

sys.path.insert(0, r"C:\Users\llll\.agents\skills\lceda-layout-skill\tools")
import cli_bridge as cb

M = 39.37007874
BASE = pathlib.Path(r"H:\DSH-Projects\xiao_esp32-底座\hardware\XIAO-UNIVERSAL-BASE")
EV141 = BASE / "evidence/v14_1-cleanup-20261227"
WP = EV141 / "work-project"
EPRJ = WP / "XIAO 通用扩展底板 v14.eprj3"
EPCB = WP / "pcb/XIAO-BASE-V14-PCB.epcb2"
SCRIPTS = EV141 / "scripts"
EXP_DIR = EV141 / "exports"
RND_DIR = EV141 / "renders"
GC_DIR = EV141 / "gerber-check"
TOOLS = pathlib.Path(r"C:\Users\llll\.agents\skills\lceda-layout-skill\tools")
RULES_YAML = pathlib.Path(r"C:\Users\llll\.agents\skills\lceda-layout-skill\rules\lceda-rules.yaml")


def write_simple_xlsx(out_path, rows, sheet_name="SMT_CPL"):
    def col_letter(idx):
        s, n = "", idx + 1
        while n > 0:
            n, rem = divmod(n - 1, 26)
            s = chr(65 + rem) + s
        return s

    sheet_rows = []
    for r_i, row in enumerate(rows, 1):
        cells = []
        for c_i, val in enumerate(row):
            ref = f"{col_letter(c_i)}{r_i}"
            txt = xml_esc("" if val is None else str(val))
            cells.append(f'<c r="{ref}" t="inlineStr"><is><t>{txt}</t></is></c>')
        sheet_rows.append(f'<row r="{r_i}">{"".join(cells)}</row>')

    sheet_xml = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">'
        f'<sheetData>{"".join(sheet_rows)}</sheetData></worksheet>'
    )
    wb_xml = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" '
        'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
        f'<sheets><sheet name="{xml_esc(sheet_name)}" sheetId="1" r:id="rId1"/></sheets></workbook>'
    )
    wb_rels = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/>'
        '</Relationships>'
    )
    root_rels = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/>'
        '</Relationships>'
    )
    ctypes = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
        '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
        '<Default Extension="xml" ContentType="application/xml"/>'
        '<Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>'
        '<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>'
        '</Types>'
    )
    with zipfile.ZipFile(out_path, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("[Content_Types].xml", ctypes)
        zf.writestr("_rels/.rels", root_rels)
        zf.writestr("xl/workbook.xml", wb_xml)
        zf.writestr("xl/_rels/workbook.xml.rels", wb_rels)
        zf.writestr("xl/worksheets/sheet1.xml", sheet_xml)


def fold_pcb_active(raw_lines):
    docs, cur_doc = [], None
    for ln in raw_lines:
        if "||" not in ln:
            continue
        hs, bs = ln.split("||", 1)
        br = bs[:-1] if bs.endswith("|") else bs
        try:
            h = json.loads(hs)
            b = json.loads(br) if br and br != "null" else None
        except Exception:
            continue
        tp = h.get("type")
        if tp == "DOCHEAD":
            if cur_doc is not None:
                docs.append(cur_doc)
            cur_doc = {"head": b, "records": {}, "max_tk": h.get("ticket", 0)}
        if cur_doc is None:
            continue
        tk_cur = h.get("ticket", 0)
        if tk_cur > cur_doc["max_tk"]:
            cur_doc["max_tk"] = tk_cur
        k = (tp, json.dumps(h.get("id"), separators=(",", ":")))
        if k not in cur_doc["records"] or tk_cur >= cur_doc["records"][k][0]:
            cur_doc["records"][k] = (tk_cur, h, b)
    if cur_doc is not None:
        docs.append(cur_doc)
    pcb_doc = next(d for d in docs if d["head"].get("docType") == "PCB")
    active = {
        (h.get("type"), json.dumps(h.get("id"), separators=(",", ":"))): (h, b)
        for (_, h, b) in pcb_doc["records"].values()
        if b is not None
    }
    return active, pcb_doc["max_tk"]


def main():
    for d in (EXP_DIR, RND_DIR, GC_DIR):
        d.mkdir(parents=True, exist_ok=True)
    cli = pathlib.Path(cb.detect_default_cli())

    # 1. Start from clean v14_backup .epcb2 and run ECO importChanges(undefined, true) + save
    shutil.copy2(BASE / "XIAO 通用扩展底板 v14_backup/pcb/XIAO-BASE-V14-PCB.epcb2", EPCB)
    eco_js = """
    const sleep = ms => new Promise(r => setTimeout(r, ms));
    let p = null;
    for (let i = 0; i < 60; i++) {
      p = await eda.dmt_Project.getCurrentProjectInfo();
      if (p?.uuid && p?.data?.length) break;
      await sleep(500);
    }
    await eda.dmt_Project.waitForReady(p.uuid, 30000);
    const b = p.data.find(x => x.itemType === 'Board');
    const tab = await eda.dmt_EditorControl.openDocument(b.pcb.uuid);
    await eda.dmt_EditorControl.waitForDocumentReady(tab, 30000);
    await eda.dmt_EditorControl.activateDocument(tab);
    await sleep(600);
    const ecoOk = await eda.pcb_Document.importChanges(undefined, true);
    await sleep(1800);
    const saveOk = await eda.pcb_Document.save();
    await sleep(800);
    return { ecoOk, saveOk };
    """
    opened = cb.open_project(cli, EPRJ, headless=True)
    assert opened["ok"], f"Open failed: {opened}"
    sid = opened["json"]["value"]["sessionId"]
    print(f"[1/5] Running headless ECO importChanges in {sid} ...", flush=True)
    try:
        res_eco = cb.invoke_js(cli, sid, eco_js, timeout_ms=120000)
        assert res_eco.get("ok") and (res_eco.get("json") or {}).get("ok"), f"ECO failed: {res_eco}"
        print("  ECO result:", res_eco["json"]["value"], flush=True)
    finally:
        cb.close_session(cli, sid, destroy=True)

    # 2. Apply surgical offline PCB patches on ECO-synced .epcb2
    raw_lines = EPCB.read_text(encoding="utf-8").splitlines()
    active, max_tk = fold_pcb_active(raw_lines)
    tk = max_tk + 100
    appended = []

    def emit_rec(tp, raw_id, body):
        nonlocal tk
        hdr = {"type": tp, "ticket": tk, "id": raw_id}
        tk += 1
        b_str = "null" if body is None else json.dumps(body, separators=(",", ":"), ensure_ascii=False)
        appended.append(f'{json.dumps(hdr, separators=(",", ":"), ensure_ascii=False)}||{b_str}|')

    # 2.1 Align any remaining $2N3016/$2N3023 LINE/VIA/NET records to MAX_TH / MAX_REG
    for (tp, id_json), (h, b) in active.items():
        if tp == "NET" and "$2N" in id_json:
            emit_rec("NET", h["id"], None)
        elif tp == "PAD_NET" and b.get("padNet") in ("$2N3016", "$2N3023"):
            nb = dict(b)
            nb["padNet"] = "MAX_TH" if b["padNet"] == "$2N3016" else "MAX_REG"
            emit_rec("PAD_NET", h["id"], nb)
        elif tp in ("LINE", "VIA") and b.get("netName") in ("$2N3016", "$2N3023"):
            nb = dict(b)
            nb["netName"] = "MAX_TH" if b["netName"] == "$2N3016" else "MAX_REG"
            emit_rec(tp, h["id"], nb)

    # 2.2 Update Top & Bottom Silkscreen Version Strings + J_SPI courtyard clearance
    for sid_str, patch in [
        ("adc02ee9dc6e3d44", {"text": "XIAO-BASE-V14.1", "x": round(20.30 * M, 3)}),
        ("aea83060fb0372b1", {"text": "XIAO-BASE-V14.1 2026-12-27", "mirror": False}),
        ("eb650fb46d409fb5", {"x": round(56.40 * M, 3)}),
        ("4bad90db724a2155", {"x": round(56.40 * M, 3)}),
        ("742a9925d7c98218", {"x": round(56.40 * M, 3)}),
        ("7ee48d60240540c0", {"x": round(56.40 * M, 3)}),
        ("88d53a0bc7929987", {"x": round(56.40 * M, 3)}),
    ]:
        _, ob = active[("STRING", json.dumps(sid_str))]
        nb = dict(ob)
        nb.update(patch)
        emit_rec("STRING", sid_str, nb)

    # 2.3 Reposition displaced SMD Designator ATTRs (including re-applying any reset by ECO!)
    des_by_val = {
        ob.get("value"): (oh["id"], ob)
        for (tp, _), (oh, ob) in active.items()
        if tp == "ATTR" and ob.get("key") == "Designator"
    }
    des_patches = {
        "C8": (18.22, 14.80, 0),
        "U6": (15.85, 17.85, 0),
        "R6": (15.45, 22.05, 0),
        "R8": (15.45, 20.68, 0),
        "L1": (13.80, 8.05, 0),
        "F1": (29.25, 10.45, 0),
        "D1": (36.20, 8.60, 0),
        "Q1": (45.20, 6.65, 0),
        "NTC1": (46.35, 15.55, 0),
        "Q2": (18.20, 27.85, 0),
        "R5": (44.40, 11.25, 0),
        "R11": (48.05, 10.95, 90),
        "RSENSE": (36.90, 10.80, 0),
        "FB1": (6.35, 6.55, 90),
        "C_REG": (38.35, 12.65, 0),
        "U3": (43.00, 22.60, 0),
        "R7": (14.30, 24.60, 0),
    }
    for dname, (dx, dy, ang) in des_patches.items():
        aid, ob = des_by_val[dname]
        nb = dict(ob)
        nb.update({"x": round(dx * M, 3), "y": round(dy * M, 3), "angle": ang, "fontSize": 32.008, "strokeWidth": 5.984})
        emit_rec("ATTR", aid, nb)

    # 2.4 Snap micro-rounding endpoints, split T-junctions, and fix L3 5V 135-deg turn
    def get_line(lid):
        return dict(active[("LINE", json.dumps(lid))][1])

    l_a1, l_a2 = get_line("396ac5ffedc8df07"), get_line("0d335fbf1b578def")
    l_a2["startX"], l_a2["startY"] = l_a1["endX"], l_a1["endY"]
    emit_rec("LINE", "0d335fbf1b578def", l_a2)

    l_b1, l_b2 = get_line("ba089172bc135c73"), get_line("8e2c9564b243ef0c")
    l_b2["startX"], l_b2["startY"] = l_b1["endX"], l_b1["endY"]
    emit_rec("LINE", "8e2c9564b243ef0c", l_b2)

    l_c1, l_c2 = get_line("b395c6fd0798f387"), get_line("8cf29047fc31a623")
    l_c2["startX"], l_c2["startY"] = l_c1["startX"], l_c1["startY"]
    emit_rec("LINE", "8cf29047fc31a623", l_c2)

    l_d_bus, l_d_tap = get_line("7b72b2aa572ea8ff"), get_line("b7ba7b7d4e6ddf09")
    emit_rec("LINE", "7b72b2aa572ea8ff", None)
    l_d1 = dict(l_d_bus); l_d1["endX"], l_d1["endY"] = l_d_tap["startX"], l_d_tap["startY"]
    l_d2 = dict(l_d_bus); l_d2["startX"], l_d2["startY"] = l_d_tap["startX"], l_d_tap["startY"]
    emit_rec("LINE", "7b72b2aa572ea8f1", l_d1)
    emit_rec("LINE", "7b72b2aa572ea8f2", l_d2)

    l_e_bus, l_e_tap = get_line("61ab2bb2507a7263"), get_line("9c06527c8bfd7736")
    emit_rec("LINE", "61ab2bb2507a7263", None)
    l_e1 = dict(l_e_bus); l_e1["endX"], l_e1["endY"] = l_e_tap["endX"], l_e_tap["endY"]
    l_e2 = dict(l_e_bus); l_e2["startX"], l_e2["startY"] = l_e_tap["endX"], l_e_tap["endY"]
    emit_rec("LINE", "61ab2bb2507a7261", l_e1)
    emit_rec("LINE", "61ab2bb2507a7262", l_e2)

    l_f_hor, l_f_ver = get_line("0a42da552eb29fcf"), get_line("8a2939ff79f61e30")
    vx, hy = l_f_ver["startX"], l_f_hor["endY"]
    delta = round(0.2000 * M, 4)
    jx1, jy1 = round(vx - delta, 4), hy
    jx2, jy2 = vx, round(hy - delta, 4)
    l_f_hor["startX"], l_f_hor["startY"] = jx1, jy1
    emit_rec("LINE", "0a42da552eb29fcf", l_f_hor)
    l_f_bev = dict(l_f_hor)
    l_f_bev["startX"], l_f_bev["startY"], l_f_bev["endX"], l_f_bev["endY"] = jx2, jy2, jx1, jy1
    emit_rec("LINE", "0a42da552eb29fc1", l_f_bev)
    emit_rec("LINE", "8a2939ff79f61e30", None)
    l_fv1 = dict(l_f_ver); l_fv1["endX"], l_fv1["endY"] = jx2, jy2
    l_fv2 = dict(l_f_ver); l_fv2["startX"], l_fv2["startY"] = jx2, jy2
    emit_rec("LINE", "8a2939ff79f61e31", l_fv1)
    emit_rec("LINE", "8a2939ff79f61e32", l_fv2)

    EPCB.write_text("\n".join(raw_lines + appended) + "\n", encoding="utf-8")
    print(f"[2/5] Appended {len(appended)} surgical PCB records.", flush=True)

    # 3. Official cold-reopen cli_bridge.py --drc
    print("[3/5] Running official cli_bridge.py --drc ...", flush=True)
    r_drc = subprocess.run(
        [sys.executable, str(TOOLS / "cli_bridge.py"), "--drc", str(EPRJ), "--output", str(GC_DIR / "v14_1_cli_drc.json")],
        capture_output=True, text=True
    )
    print("  cli_bridge --drc rc:", r_drc.returncode, r_drc.stdout.strip(), flush=True)
    assert r_drc.returncode == 0, f"cli_bridge --drc failed! See v14_1_cli_drc.json"

    # 4. Cold-reopen export_v14_1_all.js + SMT-only CPL
    print("[4/5] Running cold-reopen export_v14_1_all.js ...", flush=True)
    export_js = (SCRIPTS / "export_v14_1_all.js").read_text(encoding="utf-8")
    opened2 = cb.open_project(cli, EPRJ, headless=True)
    assert opened2["ok"]
    sid2 = opened2["json"]["value"]["sessionId"]
    try:
        res_exp = cb.invoke_js(cli, sid2, export_js, timeout_ms=240000)
        assert res_exp.get("ok") and (res_exp.get("json") or {}).get("ok"), f"export failed: {res_exp}"
        val = res_exp["json"]["value"]
        (EV141 / "v14_1-eda-live-components.json").write_text(
            json.dumps({"sch": val.get("liveSchComps", []), "pcb": val.get("livePcbComps", [])}, ensure_ascii=False, indent=2),
            encoding="utf-8"
        )
        slim = {k: v for k, v in val.items() if k not in ("liveSchComps", "livePcbComps")}
        (EV141 / "v14_1-cold-export-report.json").write_text(json.dumps(slim, ensure_ascii=False, indent=2), encoding="utf-8")
        print("  PCB counts=", val["counts"], "ratlineTotal=", val["ratlineTotal"], "drcTotal=", val["drcTotal"], flush=True)
        assert val["ratlineTotal"] == 0 and len(val["drcStrict"]) == 0 and val["drcTotal"] == 0 and val["missing3d"] == []
    finally:
        cb.close_session(cli, sid2, destroy=True)

    tht_prefixes = ("TP_", "J_XIAO_", "J_I2C", "J_POWER", "J_UART", "J_ANALOG", "J_SPI", "J_DEBUG_")
    cpl_raw = (EXP_DIR / "XIAO_UNIVERSAL_BASE_CPL.csv").read_bytes().decode("utf-16")
    lines_cpl = [ln for ln in cpl_raw.splitlines() if ln.strip()]
    smt_lines = [lines_cpl[0]]
    smt_rows = [[c.strip().strip('"') for c in lines_cpl[0].split("\t")]]
    for ln in lines_cpl[1:]:
        cols = [c.strip().strip('"') for c in ln.split("\t")]
        if not cols[0].startswith(tht_prefixes):
            smt_lines.append(ln)
            smt_rows.append(cols)
    assert len(smt_lines) - 1 == 42, f"Expected 42 SMD rows, got {len(smt_lines)-1}"
    (EXP_DIR / "XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.csv").write_bytes(("\r\n".join(smt_lines) + "\r\n").encode("utf-16"))
    write_simple_xlsx(EXP_DIR / "XIAO_UNIVERSAL_BASE_CPL_SMT_ONLY.xlsx", smt_rows)
    print("  Generated CPL_SMT_ONLY.csv & .xlsx (42 SMD rows)", flush=True)

    # 5. epru_reader.py, route_score.py, gerber_gate.py --strict-dfm
    print("[5/5] Running epru_reader / route_score / gerber_gate --strict-dfm ...", flush=True)
    subprocess.run([sys.executable, str(TOOLS / "epru_reader.py"), "--input", str(EPRJ), "--output", str(GC_DIR / "v14_1_board.json")], check=True)
    subprocess.run([sys.executable, str(TOOLS / "route_score.py"), "--board", str(GC_DIR / "v14_1_board.json"), "--rules", str(RULES_YAML), "--output", str(GC_DIR / "v14_1_route_audit.json")], check=True)
    subprocess.run([sys.executable, str(TOOLS / "gerber_gate.py"), "--board", str(GC_DIR / "v14_1_board.json"), "--gerber", str(EXP_DIR / "gerber.zip"), "--strict-dfm", "--output", str(GC_DIR / "v14_1_gerber_gate.json")], check=True)

    rs = json.loads((GC_DIR / "v14_1_route_audit.json").read_text(encoding="utf-8"))["metrics"]
    gg = json.loads((GC_DIR / "v14_1_gerber_gate.json").read_text(encoding="utf-8"))
    print("  route_score metrics:", json.dumps(rs, ensure_ascii=False), flush=True)
    print("  gerber_gate passed:", gg["passed"], json.dumps(gg["checks"]["cam_dfm"], ensure_ascii=False), flush=True)
    assert gg["passed"] is True and gg["checks"]["cam_dfm"]["text_on_solder_mask_count"] == 0
    print("ALL PCB & CAM GATES PASSED 100%!", flush=True)


if __name__ == "__main__":
    main()
