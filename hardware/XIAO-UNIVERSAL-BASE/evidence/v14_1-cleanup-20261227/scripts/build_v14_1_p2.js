// Build XIAO Universal Base v14 — Sheet 2_MCU (35 parts)
// v14 Electrical & Drafting Fixes:
//   [P1-02] Upgrade NTC1 (KNTC0603/10KJ3950 -> TDK NTCG163JF103FT1S, C406719, 0603 10k +/-1% B25/85=3435K +/-1%,
//           matching MAX17260 default TGain=0xEE56 / TOff=0x1DA4 / Curve=0x0025 with zero curve mismatch!)
//   [P1-03] Rewire U5.5 (V+), U5.4 (ADD0), and C6.1 to XIAO_3V3 -> eliminates cross-domain V_IH margin loss AND
//           shifts TMP102 7-bit I2C address from 0x48 to 0x49 (eliminating 0x48 collision with repo ADS1115 driver!)
//   [P2-SCH-01] Guarantee ALL 3 dashed module boxes have exact (+12, -18), #1F4E79, 12pt bold titles (fixing missing Zone 5 title);
//               clean stale MAX17048 Design Notes on C1; Version V14 / Part Number XIAO-BASE-V14
//   [P2-MFG-01] Unify Value='PZ254V-11-06P' across J_ANALOG, J_SPI, J_DEBUG_A, J_DEBUG_B so BOM merges into 1 row (Qty=4)

const LCSC_LIB = '0819f05c4eef4c71ace90d822a990e87';
const P2_UUID = 'de9c3c9860f8f0c5';
const PAGE_NAME = '2_MCU';

const PWR_COLOR = '#D90000';
const GND_COLOR = null;
const SIG_COLOR = null;

const sleep = ms => new Promise(r => setTimeout(r, ms));
let projInfo = null;
for (let i = 0; i < 60; i++) {
  projInfo = await eda.dmt_Project.getCurrentProjectInfo();
  if (projInfo?.uuid) break;
  await sleep(500);
}
if (!projInfo?.uuid) throw new Error('Project never loaded');
await eda.dmt_Project.waitForReady(projInfo.uuid, 30000);
projInfo = await eda.dmt_Project.getCurrentProjectInfo();
const schInfos = await eda.dmt_Schematic.getAllSchematicsInfo();
const PROJECT_ID = projInfo.uuid;
const SCH_NAME = schInfos?.[0]?.name || 'XIAO-BASE-V14-SCH';

const tabId = await eda.dmt_EditorControl.openDocument(P2_UUID);
if (!tabId || !(await eda.dmt_EditorControl.waitForDocumentReady(tabId))) {
  throw new Error('Failed to open/ready 2_MCU');
}

// 1. Update Title Block to V14 (Page 2/2)
const tbOk = await eda.dmt_Schematic.modifySchematicPageTitleBlock(true, {
  '@Project Name': { showTitle: false, showValue: false, value: 'XIAO 通用扩展底板 v14.1' },
  Version: { showTitle: false, showValue: false, value: 'V14.1' },
  'Part Number': { showTitle: false, showValue: false, value: 'XIAO-BASE-V14.1' },
  Drawed: { showTitle: false, showValue: false, value: 'XIAO 项目组' },
  Name: { showTitle: false, showValue: false, value: 'XIAO 通用扩展底板 v14.1 · 主控与接口' },
  Description: { showTitle: false, showValue: false, value: '2/2 · XIAO-S3(排母+顶针) / MAX17260(0x36, B3435 1% NTC) / TMP102(0x49@XIAO_3V3)' },
});

// 2. Keep 34 unchanged 2_MCU parts in place; replace ONLY NTC1 -> TDK NTCG163JF103FT1S (C406719)!
const KEEP_P2 = new Set([
  'J_XIAO_L', 'J_XIAO_R', 'C2', 'C7', 'J_POWER',
  'C1', 'U2', 'C_REG', 'NTC1', 'R1', 'R2', 'U5', 'C6',
  'J_I2C1', 'J_I2C2', 'J_I2C3', 'J_I2C4', 'FB1', 'C13', 'J_ANALOG', 'J_SPI', 'J_UART',
  'J_DEBUG_A', 'TP_EN', 'TP_TMS', 'TP_TDI', 'TP_TDO', 'TP_TCK',
  'J_DEBUG_B', 'D3', 'TP_DP', 'TP_DM', 'TP_BAT', 'TP_GND1', 'TP_GND2',
]);

const allComps = await eda.sch_PrimitiveComponent.getAll();
const allWires = await eda.sch_PrimitiveWire.getAll();
const allRects = await eda.sch_PrimitiveRectangle.getAll();
const allTexts = await eda.sch_PrimitiveText.getAll();

if (allWires.length) {
  await eda.sch_PrimitiveWire.delete(allWires.map(w => w.getState_PrimitiveId()));
}

const partsByDes = {};
const toDeleteCompIds = [];
for (const c of allComps) {
  const t = c.getState_ComponentType();
  if (t === 'part') {
    const des = c.getState_Designator();
    if (KEEP_P2.has(des) && !partsByDes[des]) {
      partsByDes[des] = c;
    } else {
      toDeleteCompIds.push(c.getState_PrimitiveId());
    }
  } else if (t === 'netflag' || t === 'netport') {
    toDeleteCompIds.push(c.getState_PrimitiveId());
  }
}
if (toDeleteCompIds.length) {
  await eda.sch_PrimitiveComponent.delete(toDeleteCompIds);
}
if (Object.keys(partsByDes).length !== 35) {
  throw new Error(`Expected 35 kept 2_MCU parts, got ${Object.keys(partsByDes).length}`);
}

// 3. Configure 3 A4 partition frames (Bottom boxes Y1=230 >= 230 per SCH-SH-03!) & exact (+12,-18) titles for ALL 3 boxes!
const rectSpecs = [
  { x: 35,  y: 785, w: 1105, h: 300 }, // Box 1: [35,1140] x [485,785] -> title (47, 767)
  { x: 35,  y: 465, w: 560,  h: 235 }, // Box 2: [35,595]  x [230,465] -> title (47, 447)
  { x: 610, y: 465, w: 530,  h: 235 }, // Box 3: [610,1140]x [230,465] -> title (622, 447)
];
const sortedRects = [...allRects].sort((a, b) => {
  const dy = b.getState_TopLeftY() - a.getState_TopLeftY();
  return Math.abs(dy) > 20 ? dy : a.getState_TopLeftX() - b.getState_TopLeftX();
});
for (let i = 0; i < sortedRects.length; i++) {
  if (i < rectSpecs.length) {
    const s = rectSpecs[i];
    await eda.sch_PrimitiveRectangle.modify(sortedRects[i].getState_PrimitiveId(), {
      topLeftX: s.x, topLeftY: s.y, width: s.w, height: s.h,
    });
  } else {
    await eda.sch_PrimitiveRectangle.delete([sortedRects[i].getState_PrimitiveId()]);
  }
}

const P2_NOTES = [
  '设计说明 · 2_MCU 主控与接口（v14.1 · 2026-12-27）',
  '1. I2C 同域与线序：R1/R2(2.2k) 与 U5 TMP102(V+/ADD0)+C6 统一接 XIAO_3V3(0x49)，',
  '   U2 MAX17260=0x36；J_I2C1~4 为 GND/3V3/SDA/SCL(勿直插 Grove 反序线)。',
  '2. 库伦计与 NTC：NTC1 为 TDK 10k±1% B25/85=3435K(NTCG163JF103FT1S)，显式命名',
  '   MAX_TH/MAX_REG，匹配 MAX17260 默认 TGain=0xEE56/TOff=0x1DA4。',
  '3. 接口约束：器件 D3(TPD2E2U06) 护 USB；J_POWER.1 仅 5V 输出禁反灌；IO 仅 3.3V；',
  '   网络 D3(GPIO4) 由 J_ANALOG.6 与 J_SPI.6 共用(禁止同时外接冲突外设)。',
  '4. 装配(仅 XIAO ESP32-S3)：2×7P H5.7 排母(耐温200°C,禁回流)与 10×顶针一律后焊。',
].join('\n');

const desiredTexts = [
  { x: 47,  y: 767, fontSize: 12, fontWeight: true,  color: '#1F4E79',
    content: '1. 主控与传感器 (XIAO-S3 排母 / MAX17260 0x36 / TMP102 0x49@XIAO_3V3 / B3435 NTC)' },
  { x: 47,  y: 447, fontSize: 12, fontWeight: true,  color: '#1F4E79',
    content: '2. I2C、模拟滤波与 GPIO 扩展 (PZ254V-11 / BLM18PG600)' },
  { x: 622, y: 447, fontSize: 12, fontWeight: true,  color: '#1F4E79',
    content: '3. JTAG/USB 调试、ESD 与弹簧顶针 (YZ160415119P / TPD2E2U06)' },
  { x: 42,  y: 35,  fontSize: 8,  fontWeight: false, color: null,
    content: P2_NOTES },
];
for (let i = 0; i < Math.max(allTexts.length, desiredTexts.length); i++) {
  if (i < desiredTexts.length && i < allTexts.length) {
    const dt = desiredTexts[i];
    const opts = { x: dt.x, y: dt.y, fontSize: dt.fontSize, fontWeight: dt.fontWeight, italic: false, content: dt.content };
    if (dt.color) opts.color = dt.color;
    await eda.sch_PrimitiveText.modify(allTexts[i].getState_PrimitiveId(), opts);
  } else if (i < desiredTexts.length) {
    const dt = desiredTexts[i];
    const nt = await eda.sch_PrimitiveText.create(dt.x, dt.y, dt.content);
    if (!nt) throw new Error('Failed to create TEXT on 2_MCU');
    const opts = { x: dt.x, y: dt.y, fontSize: dt.fontSize, fontWeight: dt.fontWeight, italic: false, content: dt.content };
    if (dt.color) opts.color = dt.color;
    await eda.sch_PrimitiveText.modify(nt.getState_PrimitiveId(), opts);
  } else {
    await eda.sch_PrimitiveText.delete([allTexts[i].getState_PrimitiveId()]);
  }
}

// 4. NTC1 (TDK NTCG163JF103FT1S) preserved directly from v14 with exact Unique ID

// 4b. Clean stale Design Notes on C1 & unify Value='PZ254V-11-06P' on J_ANALOG, J_SPI, J_DEBUG_A, J_DEBUG_B!
const propPatches = {
  C1:        { 'Design Notes': 'U2 MAX17260 BATT bypass (100nF)' },
  J_ANALOG:  { Value: 'PZ254V-11-06P' },
  J_SPI:     { Value: 'PZ254V-11-06P' },
  J_DEBUG_A: { Value: 'PZ254V-11-06P' },
  J_DEBUG_B: { Value: 'PZ254V-11-06P' },
  J_POWER:   { Value: 'PZ254V-11-04P' },
  J_I2C1:    { Value: 'PZ254V-11-04P' },
  J_I2C2:    { Value: 'PZ254V-11-04P' },
  J_I2C3:    { Value: 'PZ254V-11-04P' },
  J_I2C4:    { Value: 'PZ254V-11-04P' },
  J_UART:    { Value: 'PZ254V-11-04P' },
};
const preAttrs = await eda.sch_PrimitiveAttribute.getAll();
for (const [des, patch] of Object.entries(propPatches)) {
  const c = partsByDes[des];
  const pid = c.getState_PrimitiveId();
  const ot = { ...(c.getState_OtherProperty?.() || {}), ...patch };
  await eda.sch_PrimitiveComponent.modify(pid, { otherProperty: ot });
  for (const [k, v] of Object.entries(patch)) {
    for (const a of preAttrs) {
      if (a.getState_ParentPrimitiveId() === pid && a.getState_Key() === k) {
        await eda.sch_PrimitiveAttribute.modify(a.getState_PrimitiveId(), { value: v, valueVisible: false, keyVisible: false });
      }
    }
  }
}

// 5. Reposition ALL 35 parts with isMirror=false and safe Y>=240 inside [230,465]!
const ALL_PLACEMENTS = {
  // Box 1
  J_XIAO_L:  { x: 145,  y: 635, rotation: 0,   mirror: false },
  J_XIAO_R:  { x: 205,  y: 635, rotation: 180, mirror: false },
  C2:        { x: 365,  y: 640, rotation: 270, mirror: false },
  C7:        { x: 430,  y: 640, rotation: 270, mirror: false },
  J_POWER:   { x: 520,  y: 640, rotation: 0,   mirror: false },
  C1:        { x: 620,  y: 560, rotation: 270, mirror: false },
  U2:        { x: 735,  y: 620, rotation: 0,   mirror: false },
  C_REG:     { x: 860,  y: 585, rotation: 90,  mirror: false },
  NTC1:      { x: 635,  y: 675, rotation: 90,  mirror: false },
  R1:        { x: 960,  y: 705, rotation: 270, mirror: false },
  R2:        { x: 930,  y: 705, rotation: 270, mirror: false },
  U5:        { x: 985,  y: 620, rotation: 0,   mirror: false },
  C6:        { x: 1100, y: 595, rotation: 270, mirror: false },
  // Box 2
  J_I2C1:    { x: 95,   y: 380, rotation: 180, mirror: false },
  J_I2C2:    { x: 225,  y: 380, rotation: 180, mirror: false },
  J_I2C3:    { x: 355,  y: 380, rotation: 180, mirror: false },
  J_I2C4:    { x: 485,  y: 380, rotation: 180, mirror: false },
  FB1:       { x: 95,   y: 310, rotation: 0,   mirror: false },
  C13:       { x: 140,  y: 280, rotation: 270, mirror: false },
  J_ANALOG:  { x: 245,  y: 285, rotation: 0,   mirror: false },
  J_SPI:     { x: 400,  y: 285, rotation: 0,   mirror: false },
  J_UART:    { x: 540,  y: 285, rotation: 0,   mirror: false },
  // Box 3
  J_DEBUG_A: { x: 640,  y: 335, rotation: 180, mirror: false },
  TP_EN:     { x: 760,  y: 395, rotation: 0,   mirror: false },
  TP_TMS:    { x: 760,  y: 365, rotation: 0,   mirror: false },
  TP_TDI:    { x: 760,  y: 335, rotation: 0,   mirror: false },
  TP_TDO:    { x: 760,  y: 305, rotation: 0,   mirror: false },
  TP_TCK:    { x: 760,  y: 275, rotation: 0,   mirror: false },
  J_DEBUG_B: { x: 855,  y: 335, rotation: 180, mirror: false },
  TP_GND2:   { x: 1055, y: 430, rotation: 0,   mirror: false },
  TP_GND1:   { x: 1055, y: 395, rotation: 0,   mirror: false },
  TP_BAT:    { x: 1055, y: 330, rotation: 0,   mirror: false },
  D3:        { x: 970,  y: 280, rotation: 180, mirror: false },
  TP_DM:     { x: 1055, y: 305, rotation: 0,   mirror: false },
  TP_DP:     { x: 1055, y: 255, rotation: 0,   mirror: false },
};

for (const [des, pos] of Object.entries(ALL_PLACEMENTS)) {
  const c = partsByDes[des];
  if (!c) throw new Error('Missing part ' + des);
  await eda.sch_PrimitiveComponent.modify(c.getState_PrimitiveId(), pos);
}

// 6. Read back live pins
const pins = {};
async function refreshPins(des) {
  const pid = partsByDes[des].getState_PrimitiveId();
  const plist = await eda.sch_PrimitiveComponent.getAllPinsByPrimitiveId(pid);
  pins[des] = {};
  for (const p of plist) {
    pins[des][String(p.getState_PinNumber())] = {
      id: p.getState_PrimitiveId(),
      x: p.getState_X(),
      y: p.getState_Y(),
      name: p.getState_PinName(),
      nc: p.getState_NoConnected(),
    };
  }
}
for (const des of Object.keys(ALL_PLACEMENTS)) await refreshPins(des);

// Normalize vertical passives (Pin 1 TOP)
for (const vdes of ['C2', 'C7', 'C1', 'C6', 'C13', 'R1', 'R2']) {
  if (pins[vdes]['1'].y < pins[vdes]['2'].y) {
    const newRot = (ALL_PLACEMENTS[vdes].rotation + 180) % 360;
    ALL_PLACEMENTS[vdes].rotation = newRot;
    await eda.sch_PrimitiveComponent.modify(partsByDes[vdes].getState_PrimitiveId(), { rotation: newRot });
    await refreshPins(vdes);
  }
}
// Normalize NTC1 so Pin 1 is BOTTOM (connects to U2.1) and Pin 2 is TOP (connects to GND), matching v13 PCB pad assignment!
if (pins['NTC1']['1'].y > pins['NTC1']['2'].y) {
  const newRot = (ALL_PLACEMENTS['NTC1'].rotation + 180) % 360;
  ALL_PLACEMENTS['NTC1'].rotation = newRot;
  await eda.sch_PrimitiveComponent.modify(partsByDes['NTC1'].getState_PrimitiveId(), { rotation: newRot });
  await refreshPins('NTC1');
}
// Normalize C_REG so Pin 2 is TOP (connects to U2.11) and Pin 1 is BOTTOM (connects to GND)
if (pins['C_REG']['2'].y < pins['C_REG']['1'].y) {
  const newRot = (ALL_PLACEMENTS['C_REG'].rotation + 180) % 360;
  ALL_PLACEMENTS['C_REG'].rotation = newRot;
  await eda.sch_PrimitiveComponent.modify(partsByDes['C_REG'].getState_PrimitiveId(), { rotation: newRot });
  await refreshPins('C_REG');
}
if (pins['FB1']['1'].x > pins['FB1']['2'].x) {
  const newRot = (ALL_PLACEMENTS['FB1'].rotation + 180) % 360;
  ALL_PLACEMENTS['FB1'].rotation = newRot;
  await eda.sch_PrimitiveComponent.modify(partsByDes['FB1'].getState_PrimitiveId(), { rotation: newRot });
  await refreshPins('FB1');
}

const P = (des, num) => {
  const pt = pins[des]?.[String(num)];
  if (!pt) throw new Error(`Missing pin ${des}.${num}`);
  return pt;
};

if (!(P('J_XIAO_R', 1).x > ALL_PLACEMENTS.J_XIAO_R.x)) throw new Error('J_XIAO_R pins must face right');
if (!(P('J_DEBUG_B', 1).x > ALL_PLACEMENTS.J_DEBUG_B.x)) throw new Error('J_DEBUG_B pins must face right');
const d3_1 = P('D3', 1), d3_2 = P('D3', 2), d3_3 = P('D3', 3);
if (!(d3_2.y > d3_1.y && d3_3.x < d3_1.x)) {
  throw new Error('D3 rot=180 orientation unexpected: ' + JSON.stringify(pins.D3));
}

const labelPlacements = [];
const netFlagQueue = [];
async function wire(pts, net, color, width = 1, labelPos = null) {
  const clean = [];
  for (let i = 0; i < pts.length; i += 2) {
    const x = pts[i], y = pts[i + 1];
    if (clean.length >= 2 && Math.abs(clean[clean.length - 2] - x) < 0.01 && Math.abs(clean[clean.length - 1] - y) < 0.01) continue;
    clean.push(x, y);
  }
  if (clean.length < 4) return null;
  const w = await eda.sch_PrimitiveWire.create(clean, net || undefined, color, width, null);
  if (!w) throw new Error(`Wire create null: ${net} ${JSON.stringify(clean)}`);
  const wid = w.getState_PrimitiveId();
  if (net && labelPos) labelPlacements.push({ wid, net, x: labelPos[0], y: labelPos[1] });
  return wid;
}
function pwrFlag(net, x, y) { netFlagQueue.push({ type: 'Power', net, x, y }); }
function gndFlag(x, y)      { netFlagQueue.push({ type: 'Ground', net: 'GND', x, y }); }

// =====================================================================
// BOX 1 WIRING: XIAO MCU, Power Header, MAX17260 (B3435 NTC1), TMP102 (0x49@XIAO_3V3!)
// =====================================================================
{
  const xiaoLNets = { 1: 'D0', 2: 'D1', 3: 'D2', 4: 'D3', 5: 'D4_SDA', 6: 'D5_SCL', 7: 'D6_TX' };
  for (const [pnum, net] of Object.entries(xiaoLNets)) {
    const pt = P('J_XIAO_L', pnum);
    await wire([pt.x, pt.y, pt.x - 55, pt.y], net, SIG_COLOR, 1, [pt.x - 53, pt.y + 1]);
  }
  const xr1 = P('J_XIAO_R', 1), xr2 = P('J_XIAO_R', 2), xr3 = P('J_XIAO_R', 3);
  const xr4 = P('J_XIAO_R', 4), xr5 = P('J_XIAO_R', 5), xr6 = P('J_XIAO_R', 6), xr7 = P('J_XIAO_R', 7);
  for (const [pt, net] of [[xr3, 'XIAO_3V3'], [xr4, 'D10_MOSI'], [xr5, 'D9_MISO'], [xr6, 'D8_SCK'], [xr7, 'D7_RX']]) {
    const isPwr = (net === 'XIAO_3V3');
    await wire([pt.x, pt.y, pt.x + 65, pt.y], net, isPwr ? PWR_COLOR : SIG_COLOR, isPwr ? 2 : 1, [pt.x + 6, pt.y + 1]);
  }
  if (xr1.y < xr2.y) {
    const gndX = xr2.x + 85;
    await wire([xr2.x, xr2.y, gndX, xr2.y, gndX, xr1.y - 30], null, GND_COLOR);
    gndFlag(gndX, xr1.y - 30);
    await wire([xr1.x, xr1.y, xr1.x + 40, xr1.y, xr1.x + 40, xr1.y - 35, xr1.x + 65, xr1.y - 35, xr1.x + 65, xr1.y - 20], null, PWR_COLOR, 2);
    pwrFlag('5V', xr1.x + 65, xr1.y - 20);
  } else {
    await wire([xr1.x, xr1.y, xr1.x + 25, xr1.y, xr1.x + 25, xr1.y + 20], null, PWR_COLOR, 2);
    pwrFlag('5V', xr1.x + 25, xr1.y + 20);
    const gndDropX = xr2.x + 80;
    await wire([xr2.x, xr2.y, gndDropX, xr2.y, gndDropX, Math.min(xr1.y, xr7.y) - 15], null, GND_COLOR);
    gndFlag(gndDropX, Math.min(xr1.y, xr7.y) - 15);
  }

  const c2_1 = P('C2', 1), c2_2 = P('C2', 2);
  await wire([c2_1.x, c2_1.y, c2_1.x, c2_1.y + 20], null, PWR_COLOR, 2);
  pwrFlag('XIAO_3V3', c2_1.x, c2_1.y + 20);
  await wire([c2_2.x, c2_2.y, c2_2.x, c2_2.y - 15], null, GND_COLOR);
  gndFlag(c2_2.x, c2_2.y - 15);

  const c7_1 = P('C7', 1), c7_2 = P('C7', 2);
  const jp1 = P('J_POWER', 1), jp2 = P('J_POWER', 2), jp3 = P('J_POWER', 3), jp4 = P('J_POWER', 4);
  const c7TopY = c7_1.y + 10;
  await wire([c7_1.x, c7_1.y, c7_1.x, c7TopY], null, PWR_COLOR, 2);
  await wire([c7_1.x, c7TopY, c7_1.x, c7TopY + 15], null, PWR_COLOR, 2);
  pwrFlag('EXT_3V3', c7_1.x, c7TopY + 15);
  await wire([c7_1.x, c7TopY, 465, c7TopY, 465, jp2.y, jp2.x, jp2.y], null, PWR_COLOR, 2);
  await wire([c7_2.x, c7_2.y, c7_2.x, c7_2.y - 15], null, GND_COLOR);
  gndFlag(c7_2.x, c7_2.y - 15);
  await wire([jp1.x, jp1.y, jp1.x - 20, jp1.y, jp1.x - 20, jp1.y + 25], null, PWR_COLOR, 2);
  pwrFlag('5V', jp1.x - 20, jp1.y + 25);
  await wire([jp3.x, jp3.y, jp3.x - 15, jp3.y, jp3.x - 15, jp4.y], null, GND_COLOR);
  await wire([jp4.x, jp4.y, jp3.x - 15, jp4.y], null, GND_COLOR);
  await wire([jp3.x - 15, jp4.y, jp3.x - 15, jp4.y - 15], null, GND_COLOR);
  gndFlag(jp3.x - 15, jp4.y - 15);

  const c1_1 = P('C1', 1), c1_2 = P('C1', 2);
  const ntc_1 = P('NTC1', 1), ntc_2 = P('NTC1', 2); // Pin 1 is BOTTOM -> U2.1, Pin 2 is TOP -> GND!
  const u2_1 = P('U2', 1), u2_6 = P('U2', 6), u2_7 = P('U2', 7), u2_8 = P('U2', 8);
  const u2_9 = P('U2', 9), u2_10 = P('U2', 10), u2_11 = P('U2', 11), u2_12 = P('U2', 12);
  const u2_13 = P('U2', 13), u2_14 = P('U2', 14), u2_15 = P('U2', 15);
  const regTop = P('C_REG', 2), regBot = P('C_REG', 1);
  const r1_1 = P('R1', 1), r1_2 = P('R1', 2), r2_1 = P('R2', 1), r2_2 = P('R2', 2);
  const u5_1 = P('U5', 1), u5_2 = P('U5', 2), u5_4 = P('U5', 4), u5_5 = P('U5', 5), u5_6 = P('U5', 6);
  const c6_1 = P('C6', 1), c6_2 = P('C6', 2);

  await wire([ntc_1.x, ntc_1.y, ntc_1.x, u2_1.y, u2_1.x, u2_1.y], 'MAX_TH', SIG_COLOR, 1, [650, u2_1.y + 2]);
  await wire([ntc_2.x, ntc_2.y, ntc_2.x, ntc_2.y + 10, 670, ntc_2.y + 10, 670, ntc_2.y - 5], null, GND_COLOR);
  gndFlag(670, ntc_2.y - 5);
  await wire([c1_2.x, c1_2.y, c1_2.x, 525], null, GND_COLOR);
  gndFlag(c1_2.x, 525);
  await wire([c1_1.x, c1_1.y, 660, c1_1.y, 660, u2_7.y], null, PWR_COLOR, 2);
  await wire([660, u2_7.y, 660, u2_6.y], null, PWR_COLOR, 2);
  await wire([u2_7.x, u2_7.y, 660, u2_7.y], null, PWR_COLOR, 2);
  await wire([u2_6.x, u2_6.y, 660, u2_6.y], null, PWR_COLOR, 2);
  await wire([660, u2_6.y, 660, 615], null, PWR_COLOR, 2);
  pwrFlag('VBAT_CELL', 660, 615);

  await wire([u2_8.x, u2_8.y, 800, u2_8.y], null, GND_COLOR);
  await wire([800, u2_8.y, 805, u2_8.y, 805, 555], null, GND_COLOR);
  await wire([u2_9.x, u2_9.y, 800, u2_9.y, 800, u2_8.y], null, GND_COLOR);
  gndFlag(805, 555);
  await wire([u2_10.x, u2_10.y, 800, u2_10.y], 'VBAT_RAW', PWR_COLOR, 2, [u2_10.x + 2, u2_10.y + 2]);
  await wire([u2_11.x, u2_11.y, 835, u2_11.y, 835, regTop.y, regTop.x, regTop.y], 'MAX_REG', SIG_COLOR, 1, [837, regTop.y + 2]);
  await wire([regBot.x, regBot.y, regBot.x, 550], null, GND_COLOR);
  gndFlag(regBot.x, 550);
  await wire([u2_12.x, u2_12.y, 900, u2_12.y, 900, 550], null, GND_COLOR);
  gndFlag(900, 550);
  await wire([u2_15.x, u2_15.y, 800, u2_15.y, 800, 760, 1120, 760, 1120, 620], null, GND_COLOR);
  gndFlag(1120, 620);

  // R1 & R2 I2C pull-ups on XIAO_3V3
  await wire([u2_13.x, u2_13.y, 835, u2_13.y, 835, 660, r1_2.x, 660, r1_2.x, r1_2.y], 'D4_SDA', SIG_COLOR, 1, [u2_13.x + 15, u2_13.y + 2]);
  await wire([u2_14.x, u2_14.y, 820, u2_14.y, 820, r2_2.y, r2_2.x, r2_2.y], 'D5_SCL', SIG_COLOR, 1, [u2_14.x + 2, u2_14.y + 2]);
  await wire([r2_1.x, r2_1.y, 945, r2_1.y], null, PWR_COLOR, 2);
  await wire([945, r2_1.y, r1_1.x, r1_1.y], null, PWR_COLOR, 2);
  await wire([945, r2_1.y, 945, 740], null, PWR_COLOR, 2);
  pwrFlag('XIAO_3V3', 945, 740);

  // [P1-03] U5 TMP102: V+(pin 5), ADD0(pin 4), and C6.1 ALL on XIAO_3V3 -> I2C address 0x49 + unified XIAO_3V3 domain!
  await wire([u5_1.x, u5_1.y, u5_1.x - 45, u5_1.y], 'D5_SCL', SIG_COLOR, 1, [u5_1.x - 43, u5_1.y + 2]);
  await wire([u5_2.x, u5_2.y, u5_2.x - 10, u5_2.y, u5_2.x - 10, 580], null, GND_COLOR);
  gndFlag(u5_2.x - 10, 580);
  await wire([u5_6.x, u5_6.y, u5_6.x + 15, u5_6.y, u5_6.x + 15, 665, u5_6.x - 45, 665], 'D4_SDA', SIG_COLOR, 1, [u5_6.x - 45, 667]);

  await wire([u5_5.x, u5_5.y, 1045, u5_5.y], null, PWR_COLOR, 2);
  await wire([u5_4.x, u5_4.y, 1045, u5_4.y, 1045, u5_5.y], null, PWR_COLOR, 2);
  await wire([1045, u5_5.y, 1080, u5_5.y], null, PWR_COLOR, 2);
  await wire([1080, u5_5.y, c6_1.x, u5_5.y, c6_1.x, c6_1.y], null, PWR_COLOR, 2);
  await wire([1080, u5_5.y, 1080, u5_5.y + 35], null, PWR_COLOR, 2);
  pwrFlag('XIAO_3V3', 1080, u5_5.y + 35);
  await wire([c6_2.x, c6_2.y, c6_2.x, c6_2.y - 15], null, GND_COLOR);
  gndFlag(c6_2.x, c6_2.y - 15);
}

// =====================================================================
// BOX 2 WIRING: I2C, Analog Ferrite Filter & GPIO Expansion
// =====================================================================
{
  const i2cs = ['J_I2C1', 'J_I2C2', 'J_I2C3', 'J_I2C4'];
  const busY_SDA = 415, busY_SCL = 425;
  const sdaXs = [], sclXs = [];
  for (const des of i2cs) {
    const p1 = P(des, 1), p2 = P(des, 2), p3 = P(des, 3), p4 = P(des, 4);
    await wire([p1.x, p1.y, p1.x + 10, p1.y, p1.x + 10, p1.y - 10], null, GND_COLOR);
    gndFlag(p1.x + 10, p1.y - 10);
    await wire([p2.x, p2.y, p2.x + 35, p2.y, p2.x + 35, p2.y + 10], null, PWR_COLOR, 2);
    pwrFlag('EXT_3V3', p2.x + 35, p2.y + 10);
    const sx = p3.x + 15;
    await wire([p3.x, p3.y, sx, p3.y, sx, busY_SDA], null, SIG_COLOR, 1);
    sdaXs.push(sx);
    const cx = p4.x + 5;
    await wire([p4.x, p4.y, cx, p4.y, cx, busY_SCL], null, SIG_COLOR, 1);
    sclXs.push(cx);
  }
  for (let i = 0; i < sdaXs.length - 1; i++) {
    await wire([sdaXs[i], busY_SDA, sdaXs[i + 1], busY_SDA], i === 1 ? 'D4_SDA' : null, SIG_COLOR, 1, i === 1 ? [sdaXs[1] + 40, busY_SDA + 1] : null);
  }
  for (let i = 0; i < sclXs.length - 1; i++) {
    await wire([sclXs[i], busY_SCL, sclXs[i + 1], busY_SCL], i === 1 ? 'D5_SCL' : null, SIG_COLOR, 1, i === 1 ? [sclXs[1] + 40, busY_SCL + 1] : null);
  }

  const fb1_1 = P('FB1', 1), fb1_2 = P('FB1', 2), c13_1 = P('C13', 1), c13_2 = P('C13', 2);
  const ja1 = P('J_ANALOG', 1), ja2 = P('J_ANALOG', 2);
  await wire([fb1_1.x, fb1_1.y, 60, fb1_1.y, 60, fb1_1.y + 10], null, PWR_COLOR, 2);
  pwrFlag('EXT_3V3', 60, fb1_1.y + 10);
  await wire([fb1_2.x, fb1_2.y, c13_1.x, fb1_2.y], null, PWR_COLOR, 2);
  await wire([c13_1.x, fb1_2.y, ja1.x, ja1.y], 'ANA_3V3', PWR_COLOR, 2, [160, fb1_2.y + 2]);
  await wire([c13_1.x, fb1_2.y, c13_1.x, c13_1.y], null, PWR_COLOR, 2);
  await wire([c13_2.x, c13_2.y, c13_2.x, c13_2.y - 10], null, GND_COLOR);
  gndFlag(c13_2.x, c13_2.y - 10);

  await wire([ja2.x, ja2.y, 170, ja2.y, 170, 250], null, GND_COLOR);
  gndFlag(170, 250);
  for (const [pnum, net] of [[3, 'D0'], [4, 'D1'], [5, 'D2'], [6, 'D3']]) {
    const pt = P('J_ANALOG', pnum);
    await wire([pt.x, pt.y, pt.x - 40, pt.y], net, SIG_COLOR, 1, [pt.x - 38, pt.y + 1]);
  }
  const js1 = P('J_SPI', 1);
  await wire([js1.x, js1.y, js1.x - 80, js1.y, js1.x - 80, 260], null, GND_COLOR);
  gndFlag(js1.x - 80, 260);
  for (const [pnum, net] of [[2, 'EXT_3V3'], [3, 'D8_SCK'], [4, 'D9_MISO'], [5, 'D10_MOSI'], [6, 'D3']]) {
    const pt = P('J_SPI', pnum);
    await wire([pt.x, pt.y, pt.x - 65, pt.y], net, net === 'EXT_3V3' ? PWR_COLOR : SIG_COLOR, net === 'EXT_3V3' ? 2 : 1, [pt.x - 63, pt.y + 1]);
  }
  const ju1 = P('J_UART', 1);
  await wire([ju1.x, ju1.y, ju1.x - 75, ju1.y, ju1.x - 75, 260], null, GND_COLOR);
  gndFlag(ju1.x - 75, 260);
  for (const [pnum, net] of [[2, 'EXT_3V3'], [3, 'D6_TX'], [4, 'D7_RX']]) {
    const pt = P('J_UART', pnum);
    await wire([pt.x, pt.y, pt.x - 60, pt.y], net, net === 'EXT_3V3' ? PWR_COLOR : SIG_COLOR, net === 'EXT_3V3' ? 2 : 1, [pt.x - 58, pt.y + 1]);
  }
}

// =====================================================================
// BOX 3 WIRING: Debug (JTAG/EN), J_DEBUG_B, Rail-less USB ESD & Pogo Pins
// =====================================================================
{
  const da1 = P('J_DEBUG_A', 1);
  await wire([da1.x, da1.y, da1.x + 15, da1.y, da1.x + 15, 260], null, GND_COLOR);
  gndFlag(da1.x + 15, 260);
  const debugAMap = [
    { pin: 6, tp: 'TP_EN',  net: 'DBG_EN',  turnX: 680, lx: 690 },
    { pin: 5, tp: 'TP_TMS', net: 'DBG_TMS', turnX: 690, lx: 695 },
    { pin: 4, tp: 'TP_TDI', net: 'DBG_TDI', turnX: 700, lx: 702 },
    { pin: 3, tp: 'TP_TDO', net: 'DBG_TDO', turnX: 690, lx: 695 },
    { pin: 2, tp: 'TP_TCK', net: 'DBG_TCK', turnX: 680, lx: 690 },
  ];
  for (const m of debugAMap) {
    const a = P('J_DEBUG_A', m.pin), b = P(m.tp, 1);
    const pts = Math.abs(a.y - b.y) < 0.5 ? [a.x, a.y, b.x, b.y] : [a.x, a.y, m.turnX, a.y, m.turnX, b.y, b.x, b.y];
    await wire(pts, m.net, SIG_COLOR, 1, [m.lx, b.y + 2]);
  }

  const db1 = P('J_DEBUG_B', 1), db2 = P('J_DEBUG_B', 2), db3 = P('J_DEBUG_B', 3);
  const db4 = P('J_DEBUG_B', 4), db5 = P('J_DEBUG_B', 5), db6 = P('J_DEBUG_B', 6);
  const tpDP = P('TP_DP', 1), tpDM = P('TP_DM', 1), tpBAT = P('TP_BAT', 1);

  await wire([db6.x, db6.y, db6.x + 20, db6.y, db6.x + 20, db6.y + 15, db6.x + 55, db6.y + 15, db6.x + 55, db6.y], null, GND_COLOR);
  gndFlag(db6.x + 55, db6.y);
  await wire([db5.x, db5.y, db5.x + 55, db5.y], 'D7_RX', SIG_COLOR, 1, [db5.x + 8, db5.y + 1]);
  await wire([db4.x, db4.y, db4.x + 55, db4.y], 'D6_TX', SIG_COLOR, 1, [db4.x + 8, db4.y + 1]);
  await wire([db3.x, db3.y, tpBAT.x, tpBAT.y], 'VBAT_FUSED', PWR_COLOR, 2, [935, tpBAT.y + 2]);
  await wire([db2.x, db2.y, 905, db2.y, 905, tpDM.y, 1015, tpDM.y], 'USB_DN', SIG_COLOR, 1, [912, tpDM.y + 2]);
  await wire([1015, tpDM.y, tpDM.x, tpDM.y], null, SIG_COLOR, 1);
  await wire([1015, tpDM.y, 1015, d3_2.y, d3_2.x, d3_2.y], null, SIG_COLOR, 1);
  await wire([db1.x, db1.y, 890, db1.y, 890, tpDP.y, 1015, tpDP.y], 'USB_DP', SIG_COLOR, 1, [1002, tpDP.y + 2]);
  await wire([1015, tpDP.y, tpDP.x, tpDP.y], null, SIG_COLOR, 1);
  await wire([1015, tpDP.y, 1015, d3_1.y, d3_1.x, d3_1.y], null, SIG_COLOR, 1);
  await wire([d3_3.x, d3_3.y, d3_3.x - 15, d3_3.y, d3_3.x - 15, d3_3.y - 10], null, GND_COLOR);
  gndFlag(d3_3.x - 15, d3_3.y - 10);

  for (const tp of ['TP_GND1', 'TP_GND2']) {
    const p = P(tp, 1);
    await wire([p.x, p.y, p.x - 15, p.y, p.x - 15, p.y - 10], null, GND_COLOR);
    gndFlag(p.x - 15, p.y - 10);
  }
}

// 7. Place ALL Power & Ground NetFlags via Source API + enforce U2.2-5 & U5.3 NC
const flagErrors = [];
for (const nf of netFlagQueue) {
  const r = await eda.sch_SourcePrimitiveComponent.addNetFlag({
    projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: PAGE_NAME,
    type: nf.type, net: nf.net, x: nf.x, y: nf.y, rotation: 0, mirror: false,
  });
  if (!r?.ok) flagErrors.push({ nf, r });
}

const ncRes = [];
const u2Pid = partsByDes['U2'].getState_PrimitiveId();
for (const pnum of ['2', '3', '4', '5']) {
  ncRes.push(await eda.sch_SourcePin.setNoConnect({
    projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: PAGE_NAME,
    primitiveId: u2Pid, pinId: P('U2', pnum).id, noConnect: true,
  }));
}
const u5Pid = partsByDes['U5'].getState_PrimitiveId();
ncRes.push(await eda.sch_SourcePin.setNoConnect({
  projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: PAGE_NAME,
  primitiveId: u5Pid, pinId: P('U5', '3').id, noConnect: true,
}));

await eda.sch_Document.waitForAllDocsConsistent();

// 8. Position Wire Net Labels & Component Designator/Name Attributes cleanly
const freshAttrs = await eda.sch_PrimitiveAttribute.getAll();
const attrsByParent = {};
for (const a of freshAttrs) {
  const pid = a.getState_ParentPrimitiveId();
  if (!attrsByParent[pid]) attrsByParent[pid] = [];
  attrsByParent[pid].push(a);
}
for (const lp of labelPlacements) {
  const wAttrs = attrsByParent[lp.wid] || [];
  const nameAttr = wAttrs.find(a => a.getState_Key() === 'Name' && a.getState_Value() === lp.net)
    || wAttrs.find(a => a.getState_Key() === 'Name');
  if (nameAttr) {
    await eda.sch_PrimitiveAttribute.modify(nameAttr.getState_PrimitiveId(), {
      x: lp.x, y: lp.y, rotation: 0, fontSize: 8,
    });
  }
}

const attrOffsets = {
  // Box 1
  J_XIAO_L:  { Designator: [-18, 44],  Name: [-42, -52] },
  J_XIAO_R:  { Designator: [-18, 44],  Name: [-24, -52] },
  C2:        { Designator: [12, 5],    Name: [12, -7]   },
  C7:        { Designator: [12, 5],    Name: [12, -7]   },
  J_POWER:   { Designator: [-15, 32],  Name: [-30, -36] },
  C1:        { Designator: [-38, 6],   Name: [-38, -6]  },
  U2:        { Designator: [-30, 55],  Name: [-45, -60] },
  R1:        { Designator: [8, 5],     Name: [8, -7]    },
  R2:        { Designator: [-33, 5],   Name: [-33, -7]  },
  U5:        { Designator: [-18, 36],  Name: [-30, -32] },
  C6:        { Designator: [-32, 4],   Name: [-32, -8]  },
  C_REG:     { Designator: [-42, 6],   Name: [-44, -7]  },
  NTC1:      { Designator: [-37, 8],   Name: [-88, -6]  },
  // Box 2
  J_I2C1:    { Designator: [-42, 4],   Name: [-36, -34] },
  J_I2C2:    { Designator: [-42, 4],   Name: [-36, -34] },
  J_I2C3:    { Designator: [-42, 4],   Name: [-36, -34] },
  J_I2C4:    { Designator: [-42, 4],   Name: [-36, -34] },
  FB1:       { Designator: [-10, 12],  Name: [-38, -16] },
  C13:       { Designator: [-34, 5],   Name: [-34, -7]  },
  J_ANALOG:  { Designator: [-12, 38],  Name: [-18, -42] },
  J_SPI:     { Designator: [-12, 38],  Name: [-18, -42] },
  J_UART:    { Designator: [-12, 30],  Name: [-24, -34] },
  // Box 3
  J_DEBUG_A: { Designator: [-14, 42],  Name: [-24, -48] },
  TP_EN:     { Designator: [14, 3],    Name: [14, -8]   },
  TP_TMS:    { Designator: [14, 3],    Name: [14, -8]   },
  TP_TDI:    { Designator: [14, 3],    Name: [14, -8]   },
  TP_TDO:    { Designator: [14, 3],    Name: [14, -8]   },
  TP_TCK:    { Designator: [14, 3],    Name: [14, -8]   },
  J_DEBUG_B: { Designator: [-14, 42],  Name: [-24, -48] },
  D3:        { Designator: [-8, 28],   Name: [-36, -42] },
  TP_DP:     { Designator: [14, 3],    Name: [14, -8]   },
  TP_DM:     { Designator: [14, 3],    Name: [14, -8]   },
  TP_BAT:    { Designator: [14, 3],    Name: [14, -8]   },
  TP_GND1:   { Designator: [14, 3],    Name: [14, -8]   },
  TP_GND2:   { Designator: [14, 3],    Name: [14, -8]   },
};

for (const [des, offsets] of Object.entries(attrOffsets)) {
  const pos = ALL_PLACEMENTS[des];
  const pid = partsByDes[des].getState_PrimitiveId();
  const pAttrs = attrsByParent[pid] || [];
  for (const key of ['Designator', 'Name']) {
    if (!offsets[key]) continue;
    const a = pAttrs.find(x => x.getState_Key() === key);
    if (a) {
      await eda.sch_PrimitiveAttribute.modify(a.getState_PrimitiveId(), {
        x: pos.x + offsets[key][0],
        y: pos.y + offsets[key][1],
        rotation: 0,
      });
    }
  }
}

const saved = await eda.sch_Document.save();
await eda.sch_Document.waitForAllDocsConsistent();
await eda.sch_SourceDocument.waitForPersistReady();
await new Promise(r => setTimeout(r, 1200));
const drc = await eda.sch_Drc.check(true, false, true);

return {
  tbOk, saved, partCount: Object.keys(ALL_PLACEMENTS).length,
  flagCount: netFlagQueue.length, flagErrors, ncRes, drc,
};
