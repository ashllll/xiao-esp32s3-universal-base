// Build XIAO Universal Base v14 — Sheet 1_PWR (29 parts)
// v14 Electrical & Drafting Fixes:
//   [P1-10] Upgrade Q2 (AO3401A C5122001 -> TI CSD25402Q3A C111356, VSONP-8, RDS(on)<=12.5mOhm @ Vgs=-1.8V,
//           Drain pins 1-3 = VBAT_FUSED, Gate pin 4 = 5V, Source pins 5-9 = VSYS)
//   [P1-07] Move R8.1 (10k on U6.7 MODE/SYNC) from VSYS -> GND (Auto PFM/PWM Power-Save Mode, Iq=35uA typ)
//   [P1-01] Align Design Note #4 with dual-condition F1 PTC high-temperature derating table (XIAO <=0.15A vs 0.40A peak)
//   [P2-SCH-01] Style DW_VDD wires with #D90000 width=2 (SCH-WR-01 -> 0 WARN in check_sch_rules.py);
//               clean stale Design Notes on C3, R5, J_BAT; Version V14 / Part Number XIAO-BASE-V14

const LCSC_LIB = '0819f05c4eef4c71ace90d822a990e87';
const P1_UUID = '20d6ffaab99fe4d5';
const PAGE_NAME = '1_PWR';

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

// 0. Open and focus 1_PWR
const tabId = await eda.dmt_EditorControl.openDocument(P1_UUID);
if (!tabId || !(await eda.dmt_EditorControl.waitForDocumentReady(tabId))) {
  throw new Error('Failed to open/ready 1_PWR');
}

// 1. Update Title Block to V14 (Page 1/2) — keep showTitle/showValue=false per SCH-LB-10!
const tbOk = await eda.dmt_Schematic.modifySchematicPageTitleBlock(true, {
  '@Project Name': { showTitle: false, showValue: false, value: 'XIAO 通用扩展底板 v14.1' },
  Version: { showTitle: false, showValue: false, value: 'V14.1' },
  'Part Number': { showTitle: false, showValue: false, value: 'XIAO-BASE-V14.1' },
  Drawed: { showTitle: false, showValue: false, value: 'XIAO 项目组' },
  Name: { showTitle: false, showValue: false, value: 'XIAO 通用扩展底板 v14.1 · 电源与保护' },
  Description: { showTitle: false, showValue: false, value: '1/2 · 双向防反接(R10=1M) / 锂电保护 / 双源切换(Q2=CSD25402Q3A, R9=2.2k) / SGM62112(Auto-PFM)' },
});

// 2. Keep 28 unchanged 1_PWR parts in place (including R9 & R10 from v13); replace ONLY Q2 -> TI CSD25402Q3A!
const KEEP_P1 = new Set([
  'J_BAT', 'Q1', 'Q3', 'R5', 'R10', 'R11', 'RSENSE', 'D1', 'F1', 'C4', 'C5',
  'U3', 'U4', 'R3', 'C3', 'R4',
  'D2', 'Q2', 'R9', 'C8', 'C11', 'U6', 'L1', 'C9', 'C10', 'C12', 'R8', 'R6', 'R7',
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
    if (KEEP_P1.has(des) && !partsByDes[des]) {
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
if (Object.keys(partsByDes).length !== 29) {
  throw new Error(`Expected 29 kept 1_PWR parts, got ${Object.keys(partsByDes).length}`);
}

// 3. Configure 2 spacious A4 partition frames & titles (+12,-18 exact) + v14 Design Notes (fontSize 8, x<455)
const rectSpecs = [
  { x: 35,  y: 785, w: 530, h: 550 }, // Block 1: [35,565] x [235,785]
  { x: 585, y: 785, w: 555, h: 550 }, // Block 2: [585,1140] x [235,785]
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

const P1_NOTES = [
  '设计说明 · 1_PWR 电源与保护（v14.1 · 2026-12-27）',
  '1. 防反接与锁死耗电：Q1(CSD25402Q3A)+Q3(AO3400A)+R5(100k)+R10(1M)+R11(10k)',
  '   双向零倒灌；过放锁定时耗电~25.2µA(R5+R11+Q3占22.7µA,R10占2.5µA,1月内补电)。',
  '2. 双源理想路径：Q2 为 TI CSD25402Q3A(7.7/8.9mΩ@-4.5V,13.3/15.9mΩ@-2.5V,',
  '   74/300mΩ@-1.8V,满载限VBAT≥3.0V)；R9=2.2k 抑 D2(SS34) 高温反漏抬升 Q2.G。',
  '3. 保护与钳位：U3 S-8261ABRMD(Vcu=4.275V/Vdl=2.50V/Viov1=0.15V) + U4 FS8205A',
  '   + D1 ESD4V5D3BA(Vcl=5~5.5V typ/7~7.5V max,禁>4.5V直灌) + F1 2.0A/6V PTC。',
  '4. EXT_3V3 持续电流(SGM62112 升压区≤0.80A & F1 降额,@25/50/60/70/85°C)：',
  '   VBAT≥3.6V:≤0.80/0.80/0.70/0.60/0.40A；3.0V:≤0.80/0.65/0.55/0.45/0.30A；USB≤1.2A。',
  '5. U6 SGM62112：R8 接 GND 启用 Auto PFM/PWM(待机~35µA)；首板待实测验证。',
].join('\n');

const desiredTexts = [
  { x: 47,  y: 767, fontSize: 12, fontWeight: true,  color: '#1F4E79',
    content: '1. 电池输入与双向防反接/保护 (Q1+Q3 / S-8261ABRMD / FS8205A / ESD4V5 / 2A PTC)' },
  { x: 597, y: 767, fontSize: 12, fontWeight: true,  color: '#1F4E79',
    content: '2. 双源电源路径与 3.3V 转换 (SS34 / CSD25402Q3A / SGM62112-3.3 Auto-PFM)' },
  { x: 42,  y: 35,  fontSize: 8,  fontWeight: false, color: null,
    content: P1_NOTES },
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
    if (!nt) throw new Error('Failed to create TEXT on 1_PWR');
    const opts = { x: dt.x, y: dt.y, fontSize: dt.fontSize, fontWeight: dt.fontWeight, italic: false, content: dt.content };
    if (dt.color) opts.color = dt.color;
    await eda.sch_PrimitiveText.modify(nt.getState_PrimitiveId(), opts);
  } else {
    await eda.sch_PrimitiveText.delete([allTexts[i].getState_PrimitiveId()]);
  }
}

// 4. Q2 (TI CSD25402Q3A) preserved directly from v14 with exact Unique ID

// 4b. Clean stale Design Notes on C3, R5, J_BAT
const notePatches = {
  C3:    'U3 S-8261ABRMD VDD bypass to BAT_NEG (100nF)',
  R5:    'Q1 CSD25402Q3A gate-source pull-up resistor (100k)',
  J_BAT: 'Horizontal SMD PH2.0; pin1=BAT_POS_RAW, pin2=BAT_NEG',
};
const preAttrs = await eda.sch_PrimitiveAttribute.getAll();
for (const [des, newNote] of Object.entries(notePatches)) {
  const c = partsByDes[des];
  const pid = c.getState_PrimitiveId();
  const ot = { ...(c.getState_OtherProperty?.() || {}), 'Design Notes': newNote };
  await eda.sch_PrimitiveComponent.modify(pid, { otherProperty: ot });
  for (const a of preAttrs) {
    if (a.getState_ParentPrimitiveId() === pid && a.getState_Key() === 'Design Notes') {
      await eda.sch_PrimitiveAttribute.modify(a.getState_PrimitiveId(), { value: newNote, valueVisible: false, keyVisible: false });
    }
  }
}

// 5. Reposition ALL 29 parts with isMirror=false (ZERO mirroring!)
const ALL_PLACEMENTS = {
  // Block 1
  J_BAT:  { x: 85,  y: 690, rotation: 180, mirror: false },
  R10:    { x: 140, y: 610, rotation: 270, mirror: false },
  Q1:     { x: 205, y: 690, rotation: 0,   mirror: false },
  Q3:     { x: 190, y: 560, rotation: 0,   mirror: false },
  R5:     { x: 235, y: 645, rotation: 0,   mirror: false },
  R11:    { x: 200, y: 615, rotation: 270, mirror: false },
  RSENSE: { x: 310, y: 690, rotation: 0,   mirror: false },
  D1:     { x: 350, y: 615, rotation: 270, mirror: false },
  F1:     { x: 415, y: 695, rotation: 0,   mirror: false },
  C4:     { x: 475, y: 635, rotation: 270, mirror: false },
  C5:     { x: 525, y: 635, rotation: 270, mirror: false },
  U4:     { x: 165, y: 395, rotation: 0,   mirror: false },
  U3:     { x: 340, y: 395, rotation: 0,   mirror: false },
  R3:     { x: 440, y: 425, rotation: 270, mirror: false },
  C3:     { x: 490, y: 370, rotation: 270, mirror: false },
  R4:     { x: 525, y: 425, rotation: 270, mirror: false },
  // Block 2 (D2 at y=715 clearing title cleanly, Q2 VSONP-8 upright rot=0 at (695,635), R9 at (705,535), R8->GND at (1015,380))
  D2:     { x: 705, y: 715, rotation: 180, mirror: false },
  Q2:     { x: 695, y: 635, rotation: 0,   mirror: false },
  R9:     { x: 705, y: 535, rotation: 270, mirror: false },
  C8:     { x: 840, y: 640, rotation: 270, mirror: false },
  C11:    { x: 900, y: 640, rotation: 270, mirror: false },
  U6:     { x: 880, y: 410, rotation: 0,   mirror: false },
  L1:     { x: 750, y: 385, rotation: 90,  mirror: false },
  C9:     { x: 700, y: 375, rotation: 270, mirror: false },
  C10:    { x: 655, y: 375, rotation: 270, mirror: false },
  C12:    { x: 610, y: 375, rotation: 270, mirror: false },
  R8:     { x: 1015,y: 380, rotation: 180, mirror: false },
  R6:     { x: 1065,y: 330, rotation: 180, mirror: false },
  R7:     { x: 1020,y: 290, rotation: 270, mirror: false },
};

for (const [des, pos] of Object.entries(ALL_PLACEMENTS)) {
  const c = partsByDes[des];
  if (!c) throw new Error('Missing part ' + des);
  await eda.sch_PrimitiveComponent.modify(c.getState_PrimitiveId(), pos);
}

// 6. Read back LIVE pin coordinates for ALL 29 parts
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

// Normalize vertical passives so Pin 1 is TOP
for (const vdes of ['R10', 'R11', 'C4', 'C5', 'R3', 'C3', 'R4', 'R9', 'C8', 'C11', 'C9', 'C10', 'C12', 'R7', 'D1']) {
  if (pins[vdes]['1'].y < pins[vdes]['2'].y) {
    const fresh = await eda.sch_PrimitiveComponent.get(partsByDes[vdes].getState_PrimitiveId());
    const newRot = ((fresh.getState_Rotation() || 0) + 180) % 360;
    ALL_PLACEMENTS[vdes].rotation = newRot;
    await eda.sch_PrimitiveComponent.modify(partsByDes[vdes].getState_PrimitiveId(), { rotation: newRot });
    await refreshPins(vdes);
  }
}
// Normalize horizontal passives so Pin 1 is LEFT (R6 & R8 keep Pin 1 RIGHT!)
for (const hdes of ['R5', 'RSENSE', 'F1']) {
  if (pins[hdes]['1'].x > pins[hdes]['2'].x) {
    const fresh = await eda.sch_PrimitiveComponent.get(partsByDes[hdes].getState_PrimitiveId());
    const newRot = ((fresh.getState_Rotation() || 0) + 180) % 360;
    ALL_PLACEMENTS[hdes].rotation = newRot;
    await eda.sch_PrimitiveComponent.modify(partsByDes[hdes].getState_PrimitiveId(), { rotation: newRot });
    await refreshPins(hdes);
  }
}
for (const rdes of ['R6', 'R8']) {
  if (pins[rdes]['1'].x < pins[rdes]['2'].x) {
    const fresh = await eda.sch_PrimitiveComponent.get(partsByDes[rdes].getState_PrimitiveId());
    const newRot = ((fresh.getState_Rotation() || 0) + 180) % 360;
    ALL_PLACEMENTS[rdes].rotation = newRot;
    await eda.sch_PrimitiveComponent.modify(partsByDes[rdes].getState_PrimitiveId(), { rotation: newRot });
    await refreshPins(rdes);
  }
}

const P = (des, num) => {
  const pt = pins[des]?.[String(num)];
  if (!pt) throw new Error(`Missing pin ${des}.${num}`);
  return pt;
};

// Hard orientation assertions (E13!)
const jb1 = P('J_BAT', 1), jb2 = P('J_BAT', 2), jb3 = P('J_BAT', 3), jb4 = P('J_BAT', 4);
if (!(jb1.x > ALL_PLACEMENTS.J_BAT.x && jb2.x > ALL_PLACEMENTS.J_BAT.x)) {
  throw new Error('J_BAT pins should face right: ' + JSON.stringify(pins.J_BAT));
}
const u6_1 = P('U6', 1), u6_5 = P('U6', 5), u6_10 = P('U6', 10);
if (!(u6_1.x < ALL_PLACEMENTS.U6.x && u6_10.x > ALL_PLACEMENTS.U6.x)) {
  throw new Error('U6 unmirrored should have 1-5 LEFT and 6-10 RIGHT: ' + JSON.stringify(pins.U6));
}
const d1_1 = P('D1', 1), d1_2 = P('D1', 2);
const d2_1 = P('D2', 1), d2_2 = P('D2', 2);
const q2_1 = P('Q2', 1), q2_2 = P('Q2', 2), q2_3 = P('Q2', 3), q2_4 = P('Q2', 4);
const q2_5 = P('Q2', 5), q2_6 = P('Q2', 6), q2_7 = P('Q2', 7), q2_8 = P('Q2', 8), q2_9 = P('Q2', 9);
const q3_1 = P('Q3', 1), q3_2 = P('Q3', 2), q3_3 = P('Q3', 3);
const l1_1 = P('L1', 1), l1_2 = P('L1', 2);
if (!(d2_2.x < d2_1.x)) throw new Error('D2 orientation unexpected');
if (!(q2_1.x < ALL_PLACEMENTS.Q2.x && q2_4.x < ALL_PLACEMENTS.Q2.x && q2_9.x > ALL_PLACEMENTS.Q2.x)) {
  throw new Error('Q2 CSD25402Q3A orientation unexpected: ' + JSON.stringify(pins.Q2));
}
if (!(q3_1.x < q3_3.x && q3_3.y > q3_2.y)) throw new Error('Q3 orientation unexpected');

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
// BLOCK 1 WIRING (with DW_VDD styled PWR_COLOR width=2 per SCH-WR-01!)
// =====================================================================
{
  const q1_1 = P('Q1', 1), q1_2 = P('Q1', 2), q1_3 = P('Q1', 3), q1_4 = P('Q1', 4);
  const q1_5 = P('Q1', 5), q1_6 = P('Q1', 6), q1_7 = P('Q1', 7), q1_8 = P('Q1', 8), q1_9 = P('Q1', 9);
  const r5_1 = P('R5', 1), r5_2 = P('R5', 2);
  const r10_1 = P('R10', 1), r10_2 = P('R10', 2);
  const r11_1 = P('R11', 1), r11_2 = P('R11', 2);
  const rs1 = P('RSENSE', 1), rs2 = P('RSENSE', 2);
  const f1_1 = P('F1', 1), f1_2 = P('F1', 2);
  const c4_1 = P('C4', 1), c4_2 = P('C4', 2);
  const c5_1 = P('C5', 1), c5_2 = P('C5', 2);
  const u4_1 = P('U4', 1), u4_2 = P('U4', 2), u4_3 = P('U4', 3), u4_4 = P('U4', 4);
  const u4_5 = P('U4', 5), u4_6 = P('U4', 6);
  const u3_1 = P('U3', 1), u3_2 = P('U3', 2), u3_3 = P('U3', 3), u3_5 = P('U3', 5), u3_6 = P('U3', 6);
  const r3_1 = P('R3', 1), r3_2 = P('R3', 2);
  const c3_1 = P('C3', 1), c3_2 = P('C3', 2);
  const r4_1 = P('R4', 1), r4_2 = P('R4', 2);

  const gx = 50;
  const topShield = jb4.y > jb3.y ? jb4 : jb3;
  const botShield = jb4.y > jb3.y ? jb3 : jb4;
  const joinY = botShield.y - 10;
  const flagY = botShield.y - 20;
  await wire([topShield.x, topShield.y, topShield.x, topShield.y + 5, gx, topShield.y + 5, gx, joinY, botShield.x, joinY], null, GND_COLOR);
  await wire([botShield.x, botShield.y, botShield.x, joinY], null, GND_COLOR);
  await wire([botShield.x, joinY, botShield.x, flagY], null, GND_COLOR);
  gndFlag(botShield.x, flagY);

  const q1BusX = q1_1.x - 10; // 175
  if (jb1.y < jb2.y) {
    await wire([jb2.x, jb2.y, 115, jb2.y, 115, 735, 45, 735, 45, 525, 110, 525], null, SIG_COLOR, 1);
    await wire([jb1.x, jb1.y, r10_1.x, jb1.y], 'BAT_POS_RAW', PWR_COLOR, 2, [120, jb1.y + 4]);
    await wire([r10_1.x, jb1.y, 160, jb1.y], null, PWR_COLOR, 2);
    await wire([160, jb1.y, q1BusX, jb1.y], null, PWR_COLOR, 2);
    await wire([r10_1.x, jb1.y, r10_1.x, r10_1.y], null, PWR_COLOR, 2);
    await wire([160, jb1.y, 160, q3_1.y, q3_1.x, q3_1.y], null, PWR_COLOR, 2);
    await wire([q1_1.x, q1_1.y, q1BusX, q1_1.y, q1BusX, q1_2.y], null, PWR_COLOR, 2);
    await wire([q1_2.x, q1_2.y, q1BusX, q1_2.y], null, PWR_COLOR, 2);
    await wire([q1BusX, q1_2.y, q1BusX, q1_3.y], null, PWR_COLOR, 2);
    await wire([q1_3.x, q1_3.y, q1BusX, q1_3.y], null, PWR_COLOR, 2);
    await wire([q1BusX, q1_3.y, q1BusX, jb1.y], null, PWR_COLOR, 2);
  } else {
    await wire([jb1.x, jb1.y, r10_1.x, jb1.y], 'BAT_POS_RAW', PWR_COLOR, 2, [104, jb1.y + 4]);
    await wire([r10_1.x, jb1.y, 160, jb1.y], null, PWR_COLOR, 2);
    await wire([160, jb1.y, q1BusX, jb1.y], null, PWR_COLOR, 2);
    await wire([r10_1.x, jb1.y, r10_1.x, r10_1.y], null, PWR_COLOR, 2);
    await wire([160, jb1.y, 160, q3_1.y, q3_1.x, q3_1.y], null, PWR_COLOR, 2);
    await wire([q1_1.x, q1_1.y, q1BusX, q1_1.y, q1BusX, q1_2.y], null, PWR_COLOR, 2);
    await wire([q1_2.x, q1_2.y, q1BusX, q1_2.y], null, PWR_COLOR, 2);
    await wire([q1BusX, q1_2.y, q1BusX, jb1.y], null, PWR_COLOR, 2);
    await wire([q1BusX, jb1.y, q1BusX, q1_3.y, q1_3.x, q1_3.y], null, PWR_COLOR, 2);
    await wire([jb2.x, jb2.y, 110, jb2.y, 110, 525], null, SIG_COLOR, 1);
  }

  await wire([110, 525, r10_2.x, 525], null, SIG_COLOR, 1);
  await wire([r10_2.x, 525, q3_2.x, 525, q3_2.x, q3_2.y], null, SIG_COLOR, 1);
  await wire([r10_2.x, 525, r10_2.x, r10_2.y], null, SIG_COLOR, 1);
  await wire([110, 525, 110, 470, 65, 470, 65, u4_1.y, u4_1.x, u4_1.y], 'BAT_NEG', SIG_COLOR, 1, [68, 472]);

  const q1GateX = q1_4.x - 5;
  await wire([q1_4.x, q1_4.y, q1GateX, q1_4.y, q1GateX, r5_1.y, r11_1.x, r5_1.y], 'Q1_GATE', SIG_COLOR, 1, [168, 634]);
  await wire([r11_1.x, r5_1.y, r5_1.x, r5_1.y], null, SIG_COLOR, 1);
  await wire([r11_1.x, r5_1.y, r11_1.x, r11_1.y], null, SIG_COLOR, 1);

  await wire([r11_2.x, r11_2.y, q3_3.x, q3_3.y], 'Q3_DRAIN', SIG_COLOR, 1, [206, 586]);

  const q1SrcX = q1_9.x + 10;
  await wire([q1_9.x, q1_9.y, q1SrcX, q1_9.y, q1SrcX, q1_8.y], null, PWR_COLOR, 2);
  await wire([q1_8.x, q1_8.y, q1SrcX, q1_8.y], null, PWR_COLOR, 2);
  await wire([q1SrcX, q1_8.y, q1SrcX, q1_7.y], null, PWR_COLOR, 2);
  await wire([q1_7.x, q1_7.y, q1SrcX, q1_7.y], null, PWR_COLOR, 2);
  await wire([q1SrcX, q1_7.y, q1SrcX, q1_6.y], null, PWR_COLOR, 2);
  await wire([q1_6.x, q1_6.y, q1SrcX, q1_6.y], null, PWR_COLOR, 2);
  await wire([q1SrcX, q1_6.y, q1SrcX, q1_5.y, q1_5.x, q1_5.y], null, PWR_COLOR, 2);
  await wire([r5_2.x, r5_2.y, q1SrcX, r5_2.y, q1SrcX, q1_5.y], null, PWR_COLOR, 2);
  await wire([q1SrcX, rs1.y, 270, rs1.y], null, PWR_COLOR, 2);
  await wire([270, rs1.y, rs1.x, rs1.y], null, PWR_COLOR, 2);
  await wire([270, rs1.y, 270, 735], null, PWR_COLOR, 2);
  pwrFlag('VBAT_CELL', 270, 735);

  await wire([rs2.x, rs2.y, d1_1.x, rs2.y], null, PWR_COLOR, 2);
  await wire([d1_1.x, rs2.y, f1_1.x, f1_1.y], null, PWR_COLOR, 2);
  await wire([d1_1.x, rs2.y, d1_1.x, 735], null, PWR_COLOR, 2);
  pwrFlag('VBAT_RAW', d1_1.x, 735);
  await wire([d1_1.x, rs2.y, d1_1.x, d1_1.y], null, PWR_COLOR, 2);
  await wire([d1_2.x, d1_2.y, d1_2.x, d1_2.y - 20], null, GND_COLOR);
  gndFlag(d1_2.x, d1_2.y - 20);

  await wire([f1_2.x, f1_2.y, c4_1.x, f1_2.y], null, PWR_COLOR, 2);
  await wire([c4_1.x, f1_2.y, 500, f1_2.y], null, PWR_COLOR, 2);
  await wire([500, f1_2.y, c5_1.x, f1_2.y, c5_1.x, c5_1.y], null, PWR_COLOR, 2);
  await wire([c4_1.x, f1_2.y, c4_1.x, c4_1.y], null, PWR_COLOR, 2);
  await wire([500, f1_2.y, 500, f1_2.y + 20], null, PWR_COLOR, 2);
  pwrFlag('VBAT_FUSED', 500, f1_2.y + 20);

  const c45Mid = 500;
  await wire([c4_2.x, c4_2.y, c4_2.x, c4_2.y - 10, c45Mid, c4_2.y - 10], null, GND_COLOR);
  await wire([c45Mid, c4_2.y - 10, c5_2.x, c4_2.y - 10, c5_2.x, c5_2.y], null, GND_COLOR);
  await wire([c45Mid, c4_2.y - 10, c45Mid, c4_2.y - 20], null, GND_COLOR);
  gndFlag(c45Mid, c4_2.y - 20);

  await wire([u4_2.x, u4_2.y, u4_2.x - 20, u4_2.y], 'PROT_CD', SIG_COLOR, 1, [u4_2.x - 55, u4_2.y + 2]);
  await wire([u4_3.x, u4_3.y, 55, u4_3.y, 55, 445], null, GND_COLOR);
  gndFlag(55, 445);
  await wire([u4_6.x, u4_6.y, u3_1.x, u3_1.y], 'DW_OD', SIG_COLOR, 1, [252, u3_1.y + 2]);
  await wire([u4_4.x, u4_4.y, u3_3.x, u3_3.y], 'DW_OC', SIG_COLOR, 1, [252, u3_3.y + 2]);
  await wire([u4_5.x, u4_5.y, u4_5.x + 20, u4_5.y], 'PROT_CD', SIG_COLOR, 1, [u4_5.x - 5, u4_5.y + 2]);

  await wire([u3_2.x, u3_2.y, u3_2.x - 45, u3_2.y], 'DW_CSI', SIG_COLOR, 1, [u3_2.x - 43, u3_2.y + 2]);
  await wire([u3_6.x, u3_6.y, u3_6.x + 50, u3_6.y], 'BAT_NEG', SIG_COLOR, 1, [u3_6.x + 6, u3_6.y + 2]);

  // [P2-SCH-01] DW_VDD is a supply net -> style #D90000 width=2 per SCH-WR-01!
  await wire([u3_5.x, u3_5.y, r3_2.x, u3_5.y], 'DW_VDD', PWR_COLOR, 2, [u3_5.x + 15, u3_5.y + 2]);
  await wire([r3_2.x, u3_5.y, r3_2.x, r3_2.y], null, PWR_COLOR, 2);
  await wire([r3_2.x, u3_5.y, c3_1.x, u3_5.y, c3_1.x, c3_1.y], null, PWR_COLOR, 2);
  await wire([r3_1.x, r3_1.y, r3_1.x, r3_1.y + 15], null, PWR_COLOR, 2);
  pwrFlag('VBAT_CELL', r3_1.x, r3_1.y + 15);
  await wire([c3_2.x, c3_2.y, c3_2.x, c3_2.y - 5, c3_2.x + 55, c3_2.y - 5], 'BAT_NEG', SIG_COLOR, 1, [c3_2.x + 15, c3_2.y - 3]);

  await wire([r4_1.x, r4_1.y, r4_1.x, r4_1.y + 5, r4_1.x - 45, r4_1.y + 5], 'DW_CSI', SIG_COLOR, 1, [r4_1.x - 43, r4_1.y + 7]);
  await wire([r4_2.x, r4_2.y, r4_2.x, r4_2.y - 10], null, GND_COLOR);
  gndFlag(r4_2.x, r4_2.y - 10);
}

// =====================================================================
// BLOCK 2 WIRING: Dual-Source Power-Path (Q2=CSD25402Q3A, R9=2.2k) & U6 (R8->GND Auto-PFM)
// =====================================================================
{
  const r9_1 = P('R9', 1), r9_2 = P('R9', 2);
  const c8_1 = P('C8', 1), c8_2 = P('C8', 2);
  const c11_1 = P('C11', 1), c11_2 = P('C11', 2);
  const u6_2 = P('U6', 2), u6_3 = P('U6', 3), u6_4 = P('U6', 4);
  const u6_6 = P('U6', 6), u6_7 = P('U6', 7), u6_8 = P('U6', 8), u6_9 = P('U6', 9), u6_11 = P('U6', 11);
  const c9_1 = P('C9', 1), c9_2 = P('C9', 2);
  const c10_1 = P('C10', 1), c10_2 = P('C10', 2);
  const c12_1 = P('C12', 1), c12_2 = P('C12', 2);
  const r8_1 = P('R8', 1), r8_2 = P('R8', 2);
  const r6_1 = P('R6', 1), r6_2 = P('R6', 2);
  const r7_1 = P('R7', 1), r7_2 = P('R7', 2);

  // D2.2 (5V input) -> left to 645 -> UP 15 to 5V Power flag
  await wire([d2_2.x, d2_2.y, 645, d2_2.y, 645, d2_2.y + 15], null, PWR_COLOR, 2);
  pwrFlag('5V', 645, d2_2.y + 15);

  // Q2 Drain (Pins 1, 2, 3 = VBAT_FUSED) -> Drain bus at q2DrnX = q2_1.x - 15 -> left to 615 -> UP 20 to VBAT_FUSED Power flag
  const q2DrnX = q2_1.x - 15; // 660 (with Q2 at x=695, q2_1.x=675 -> q2DrnX=660)
  await wire([q2_1.x, q2_1.y, q2DrnX, q2_1.y, q2DrnX, q2_2.y], null, PWR_COLOR, 2);
  await wire([q2_2.x, q2_2.y, q2DrnX, q2_2.y], null, PWR_COLOR, 2);
  await wire([q2DrnX, q2_2.y, q2DrnX, q2_3.y, q2_3.x, q2_3.y], null, PWR_COLOR, 2);
  await wire([q2DrnX, q2_3.y, 615, q2_3.y, 615, q2_3.y + 20], null, PWR_COLOR, 2);
  pwrFlag('VBAT_FUSED', 615, q2_3.y + 20);

  // Q2 Gate (Pin 4 = 5V) -> left 10 -> down to y=575 -> left to 630 (5V Power flag) & right to R9.1!
  const q2GateX = q2_4.x - 10;
  const q2GateBusY = 575;
  await wire([q2_4.x, q2_4.y, q2GateX, q2_4.y, q2GateX, q2GateBusY], null, PWR_COLOR, 2);
  await wire([q2GateX, q2GateBusY, 630, q2GateBusY, 630, q2GateBusY + 15], null, PWR_COLOR, 2);
  pwrFlag('5V', 630, q2GateBusY + 15);
  await wire([q2GateX, q2GateBusY, r9_1.x, q2GateBusY, r9_1.x, r9_1.y], null, PWR_COLOR, 2);
  await wire([r9_2.x, r9_2.y, r9_2.x, r9_2.y - 15], null, GND_COLOR);
  gndFlag(r9_2.x, r9_2.y - 15);

  // Q2 Source (Pins 5..9 = VSYS) + D2.1 (VSYS) -> VSYS bus at y=675 -> C8.1 & C11.1
  const q2SrcX = q2_9.x + 15; // 750
  const vsysBusY = 675;
  await wire([q2_9.x, q2_9.y, q2SrcX, q2_9.y, q2SrcX, q2_8.y], null, PWR_COLOR, 2);
  await wire([q2_8.x, q2_8.y, q2SrcX, q2_8.y], null, PWR_COLOR, 2);
  await wire([q2SrcX, q2_8.y, q2SrcX, q2_7.y], null, PWR_COLOR, 2);
  await wire([q2_7.x, q2_7.y, q2SrcX, q2_7.y], null, PWR_COLOR, 2);
  await wire([q2SrcX, q2_7.y, q2SrcX, q2_6.y], null, PWR_COLOR, 2);
  await wire([q2_6.x, q2_6.y, q2SrcX, q2_6.y], null, PWR_COLOR, 2);
  await wire([q2SrcX, q2_6.y, q2SrcX, q2_5.y, q2_5.x, q2_5.y], null, PWR_COLOR, 2);
  await wire([q2SrcX, q2_9.y, q2SrcX, vsysBusY, 775, vsysBusY], null, PWR_COLOR, 2);
  await wire([d2_1.x, d2_1.y, 775, d2_1.y, 775, vsysBusY], null, PWR_COLOR, 2);
  await wire([775, vsysBusY, 805, vsysBusY], null, PWR_COLOR, 2);
  await wire([805, vsysBusY, c8_1.x, vsysBusY], null, PWR_COLOR, 2);
  await wire([c8_1.x, vsysBusY, c11_1.x, vsysBusY, c11_1.x, c11_1.y], null, PWR_COLOR, 2);
  await wire([c8_1.x, vsysBusY, c8_1.x, c8_1.y], null, PWR_COLOR, 2);
  await wire([805, vsysBusY, 805, vsysBusY + 20], null, PWR_COLOR, 2);
  pwrFlag('VSYS', 805, vsysBusY + 20);

  const c811Mid = 870;
  await wire([c8_2.x, c8_2.y, c8_2.x, c8_2.y - 10, c811Mid, c8_2.y - 10], null, GND_COLOR);
  await wire([c811Mid, c8_2.y - 10, c11_2.x, c8_2.y - 10, c11_2.x, c11_2.y], null, GND_COLOR);
  await wire([c811Mid, c8_2.y - 10, c811Mid, c8_2.y - 20], null, GND_COLOR);
  gndFlag(c811Mid, c8_2.y - 20);

  // U6 LEFT SIDE
  const outY = u6_1.y;
  await wire([u6_1.x, outY, c9_1.x, outY], null, PWR_COLOR, 2);
  await wire([c9_1.x, outY, c10_1.x, outY], null, PWR_COLOR, 2);
  await wire([c10_1.x, outY, c12_1.x, outY, c12_1.x, c12_1.y], null, PWR_COLOR, 2);
  await wire([c9_1.x, outY, c9_1.x, c9_1.y], null, PWR_COLOR, 2);
  await wire([c10_1.x, outY, c10_1.x, c10_1.y], null, PWR_COLOR, 2);
  await wire([c10_1.x, outY, c10_1.x, outY + 20], null, PWR_COLOR, 2);
  pwrFlag('EXT_3V3', c10_1.x, outY + 20);

  const cOutGndY = c9_2.y - 10;
  await wire([c9_2.x, c9_2.y, c9_2.x, cOutGndY, c10_2.x, cOutGndY], null, GND_COLOR);
  await wire([c10_2.x, cOutGndY, c12_2.x, cOutGndY, c12_2.x, c12_2.y], null, GND_COLOR);
  await wire([c10_2.x, c10_2.y, c10_2.x, cOutGndY], null, GND_COLOR);
  await wire([c10_2.x, cOutGndY, c10_2.x, cOutGndY - 15], null, GND_COLOR);
  gndFlag(c10_2.x, cOutGndY - 15);

  const lTop = l1_2.y > l1_1.y ? l1_2 : l1_1;
  const lBot = l1_2.y > l1_1.y ? l1_1 : l1_2;
  await wire([u6_2.x, u6_2.y, lTop.x, u6_2.y, lTop.x, lTop.y], 'BB_SW2', SIG_COLOR, 1, [lTop.x + 12, u6_2.y + 2]);
  const pgndX = u6_3.x - 40;
  await wire([u6_3.x, u6_3.y, pgndX, u6_3.y, pgndX, u6_3.y - 20], null, GND_COLOR);
  gndFlag(pgndX, u6_3.y - 20);
  const sw1X = u6_4.x - 20;
  const sw1Y = lBot.y - 15;
  await wire([u6_4.x, u6_4.y, sw1X, u6_4.y, sw1X, sw1Y, lBot.x, sw1Y, lBot.x, lBot.y], 'BB_SW1', SIG_COLOR, 1, [lBot.x + 8, sw1Y + 2]);
  const vinX = u6_5.x - 10;
  await wire([u6_5.x, u6_5.y, vinX, u6_5.y, vinX, 300, 860, 300, 860, 315], null, PWR_COLOR, 2);
  pwrFlag('VSYS', 860, 315);

  // U6 RIGHT SIDE: FB(10)->EXT_3V3, EP(11)+GND(9)->GND, VINA(8)->VSYS, [P1-07] MODE(7)->R8.2 & R8.1->GND!
  await wire([u6_10.x, u6_10.y, 960, u6_10.y, 960, u6_10.y + 15], null, PWR_COLOR, 2);
  pwrFlag('EXT_3V3', 960, u6_10.y + 15);

  await wire([u6_11.x, u6_11.y, u6_11.x, 480, 995, 480, 995, u6_9.y, u6_9.x, u6_9.y], null, GND_COLOR);
  await wire([995, 480, 1025, 480, 1025, 460], null, GND_COLOR);
  gndFlag(1025, 460);

  await wire([u6_8.x, u6_8.y, 1060, u6_8.y, 1060, u6_8.y + 15], null, PWR_COLOR, 2);
  pwrFlag('VSYS', 1060, u6_8.y + 15);

  // [P1-07] R8 pulls U6.7 (MODE/SYNC) to GND -> Auto PFM/PWM Power-Save Mode (Iq=35uA typ)!
  await wire([u6_7.x, u6_7.y, 980, u6_7.y, 980, r8_2.y, r8_2.x, r8_2.y], 'BB_MODE', SIG_COLOR, 1, [938, u6_7.y + 2]);
  await wire([r8_1.x, r8_1.y, 1080, r8_1.y, 1080, r8_1.y - 15], null, GND_COLOR, 1);
  gndFlag(1080, r8_1.y - 15);

  await wire([u6_6.x, u6_6.y, 960, u6_6.y, 960, r6_2.y, r7_1.x, r6_2.y], 'EXT_3V3_EN', SIG_COLOR, 1, [965, r6_2.y + 3]);
  await wire([r7_1.x, r6_2.y, r6_2.x, r6_2.y], null, SIG_COLOR, 1);
  await wire([r7_1.x, r6_2.y, r7_1.x, r7_1.y], null, SIG_COLOR, 1);
  await wire([r6_1.x, r6_1.y, 1110, r6_1.y, 1110, r6_1.y + 20], null, PWR_COLOR, 2);
  pwrFlag('XIAO_3V3', 1110, r6_1.y + 20);
  await wire([r7_2.x, r7_2.y, r7_2.x, r7_2.y - 15], null, GND_COLOR);
  gndFlag(r7_2.x, r7_2.y - 15);
}

// 7. Place ALL Power & Ground NetFlags via Source API + preserve U3.4 explicit NC
const flagErrors = [];
for (const nf of netFlagQueue) {
  const r = await eda.sch_SourcePrimitiveComponent.addNetFlag({
    projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: PAGE_NAME,
    type: nf.type, net: nf.net, x: nf.x, y: nf.y, rotation: 0, mirror: false,
  });
  if (!r?.ok) flagErrors.push({ nf, r });
}

const u3Pid = partsByDes['U3'].getState_PrimitiveId();
const ncRes = await eda.sch_SourcePin.setNoConnect({
  projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: PAGE_NAME,
  primitiveId: u3Pid, pinId: P('U3', 4).id, noConnect: true,
});

await eda.sch_Document.waitForAllDocsConsistent();

// 8. Position Wire Net Labels & Component Designator/Name Attributes cleanly (only Designator & Name visible per SCH-LB-01!)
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
  // Block 1
  J_BAT:  { Designator: [-22, 48],  Name: [10, 48]   },
  Q1:     { Designator: [-22, 42],  Name: [2, 42]    },
  R10:    { Designator: [-24, 6],   Name: [-28, -6]  },
  R11:    { Designator: [12, 5],    Name: [12, -7]   },
  Q3:     { Designator: [28, 6],    Name: [28, -6]   },
  R5:     { Designator: [2, -14],   Name: [2, -24]   },
  RSENSE: { Designator: [-14, 14],  Name: [-22, -18] },
  D1:     { Designator: [14, 6],    Name: [14, -6]   },
  F1:     { Designator: [-8, 12],   Name: [-26, -24] },
  C4:     { Designator: [12, 5],    Name: [12, -7]   },
  C5:     { Designator: [12, 5],    Name: [12, -7]   },
  U4:     { Designator: [-28, 30],  Name: [2, 30]    },
  U3:     { Designator: [-15, 25],  Name: [-42, -32] },
  R3:     { Designator: [10, 5],    Name: [10, -7]   },
  C3:     { Designator: [12, 5],    Name: [12, -7]   },
  R4:     { Designator: [10, 5],    Name: [10, -7]   },
  // Block 2
  D2:     { Designator: [-24, 12],  Name: [4, 12]    },
  Q2:     { Designator: [-22, 42],  Name: [2, 42]    },
  R9:     { Designator: [12, 5],    Name: [12, -7]   },
  C8:     { Designator: [12, 5],    Name: [12, -7]   },
  C11:    { Designator: [12, 5],    Name: [12, -7]   },
  U6:     { Designator: [-38, -52], Name: [-14, -52] },
  L1:     { Designator: [-22, 8],   Name: [-38, 64]  },
  C9:     { Designator: [10, 5],    Name: [10, -7]   },
  C10:    { Designator: [10, 5],    Name: [10, -7]   },
  C12:    { Designator: [10, 5],    Name: [10, -7]   },
  R8:     { Designator: [-10, 14],  Name: [-10, -16] },
  R6:     { Designator: [-16, 10],  Name: [-10, -16] },
  R7:     { Designator: [12, 5],    Name: [12, -7]   },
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
