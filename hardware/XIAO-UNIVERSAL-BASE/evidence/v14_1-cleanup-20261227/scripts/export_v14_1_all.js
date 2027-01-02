// Cold-reopen v14 verification + live EDA component dump + full manufacturing, 3D STEP, PDF, epro2 & 2D/3D PNG exports
const EXP_DIR = (typeof __CLI__ !== 'undefined' && __CLI__?.args?.expDir) || '<REPO_ROOT>/hardware/XIAO-UNIVERSAL-BASE/evidence/v14_1-cleanup-20261227/exports/';
const RND_DIR = (typeof __CLI__ !== 'undefined' && __CLI__?.args?.rndDir) || '<REPO_ROOT>/hardware/XIAO-UNIVERSAL-BASE/evidence/v14_1-cleanup-20261227/renders/';
const M = 39.37007874;
const r4 = v => +(v / M).toFixed(4);
const sleep = ms => new Promise(r => setTimeout(r, ms));

let p = null;
for (let i = 0; i < 60; i++) {
  p = await eda.dmt_Project.getCurrentProjectInfo();
  if (p?.uuid && p?.data?.length) break;
  await sleep(500);
}
if (!p?.uuid) throw new Error('Project never loaded on cold reopen');
await eda.dmt_Project.waitForReady(p.uuid, 30000);
p = await eda.dmt_Project.getCurrentProjectInfo();

const boards = (p.data || []).filter(x => x.itemType === 'Board');
if (boards.length !== 1) throw new Error('Expected 1 board, got ' + boards.length);
const b = boards[0];
const schPages = b.schematic.page;
const pcbUuid = b.pcb.uuid;

// 1. Verify Schematic P1 & P2 ERC = 0 and capture live EDA component metadata
const schResults = [];
const liveSchComps = [];
for (const pg of schPages) {
  const tab = await eda.dmt_EditorControl.openDocument(pg.uuid);
  await eda.dmt_EditorControl.waitForDocumentReady(tab, 30000);
  await eda.dmt_EditorControl.activateDocument(tab);
  await sleep(400);
  const erc = await eda.sch_Drc.check(true, false, true);
  const comps = await eda.sch_PrimitiveComponent.getAll();
  const realComps = [];
  for (const c of comps) {
    const des = c.getState_Designator?.() || '';
    if (!des || des.startsWith('GND') || des.startsWith('PWR')) continue;
    const ot = c.getState_OtherProperty?.() || {};
    const pins = await eda.sch_PrimitiveComponent.getAllPinsByPrimitiveId(c.getState_PrimitiveId());
    realComps.push({
      sheet: pg.title,
      des,
      name: c.getState_Name?.() || '',
      manufacturer: c.getState_Manufacturer?.() || ot.Manufacturer || '',
      mpn: c.getState_ManufacturerId?.() || ot['Manufacturer Part'] || '',
      supplier: c.getState_Supplier?.() || ot.Supplier || '',
      supplierPart: c.getState_SupplierId?.() || ot['Supplier Part'] || '',
      value: ot.Value || '',
      package: ot['Supplier Footprint'] || ot.Package || '',
      otherProperty: ot,
      pinCount: (pins || []).length,
    });
  }
  liveSchComps.push(...realComps);
  schResults.push({ title: pg.title, uuid: pg.uuid, erc, totalPrimitives: comps.length, realCompCount: realComps.length });
}

// 2. Open PCB, rebuild all pours, verify stackup, 64/64 3D models, ratlines=0, strict & detailed DRC=0, save normalized PCB
const pcbTab = await eda.dmt_EditorControl.openDocument(pcbUuid);
await eda.dmt_EditorControl.waitForDocumentReady(pcbTab, 30000);
await eda.dmt_EditorControl.activateDocument(pcbTab);
await sleep(600);

let repourErr = null;
try { await eda.pcb_PrimitivePour.rebuildAllCopperRegions(); } catch (e) { repourErr = String(e); }
await sleep(1600);

const stackup = await eda.pcb_Layer.getStackup();
const curRuleName = await eda.pcb_Drc.getCurrentRuleConfigurationName();
const curRuleCfg = await eda.pcb_Drc.getCurrentRuleConfiguration();
const pcbComps = await eda.pcb_PrimitiveComponent.getAll();
const pcbPads = await eda.pcb_PrimitivePad.getAll();
const pcbLines = await eda.pcb_PrimitiveLine.getAll();
const pcbVias = await eda.pcb_PrimitiveVia.getAll();
const pcbPours = await eda.pcb_PrimitivePour.getAll();
const pcbTexts = await (eda.pcb_PrimitiveString?.getAll?.() ?? Promise.resolve([]));

const missing3d = pcbComps.filter(c => !c.getState_Model3D?.()).map(c => c.getState_Designator());

await eda.pcb_Document.startCalculatingRatline();
await sleep(900);
const rl = await eda.pcb_Document.getRatlines();
const drcStrict = await eda.pcb_Drc.check(true, true, true);
const drcDetail = await eda.pcb_Drc.checkDetailed({ includeGroups: true });
const saveOk = await eda.pcb_Document.save();
await sleep(600);

// 3. Export ALL manufacturing & archive deliverables
const exports = {};
async function saveF(key, file, fullPath) {
  if (!file) { exports[key] = { ok: false, error: 'no file' }; return; }
  const ok = await eda.sys_FileSystem.saveFileToFileSystem(fullPath, file);
  exports[key] = { ok: !!ok, size: file.size, name: file.name, path: fullPath };
}

await saveF('gerber', await eda.pcb_ManufactureData.getGerberFile('XIAO_UNIVERSAL_BASE'), EXP_DIR + 'gerber.zip');
await saveF('bomCsv', await eda.pcb_ManufactureData.getBomFile('XIAO_UNIVERSAL_BASE_BOM', 'csv'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_BOM.csv');
await saveF('bomXlsx', await eda.pcb_ManufactureData.getBomFile('XIAO_UNIVERSAL_BASE_BOM', 'xlsx'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_BOM.xlsx');
await saveF('cplCsv', await eda.pcb_ManufactureData.getPickAndPlaceFile('XIAO_UNIVERSAL_BASE_CPL', 'csv', 'mm'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_CPL.csv');
await saveF('cplXlsx', await eda.pcb_ManufactureData.getPickAndPlaceFile('XIAO_UNIVERSAL_BASE_CPL', 'xlsx', 'mm'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_CPL.xlsx');
await saveF('netlist', await eda.pcb_ManufactureData.getNetlistFile('XIAO_UNIVERSAL_BASE_NETLIST'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_NETLIST.enet');
await saveF('pcbPdf', await eda.pcb_ManufactureData.getPdfFile('XIAO_UNIVERSAL_BASE_PCB'), EXP_DIR + 'XIAO_UNIVERSAL_BASE_PCB.pdf');

try {
  const stepF = await eda.pcb_ManufactureData.get3DFile('XIAO_BASE_V14_1_3D', 'step', ['Component Model'], 'Outfit', true);
  await saveF('step3d', stepF, EXP_DIR + 'XIAO_BASE_V14_1_3D.step');
} catch (e) {
  exports.step3d = { ok: false, error: String(e) };
}

try {
  const projF = await eda.sys_FileManager.getProjectFile('XIAO_UNIVERSAL_BASE_V14_1', undefined, 'epro2');
  await saveF('epro2', projF, EXP_DIR + 'XIAO_UNIVERSAL_BASE_V14_1.epro2');
} catch (e) {
  exports.epro2 = { ok: false, error: String(e) };
}

// 4. Render 2D Canvas (All Layers + Top + Bottom), 2D Finished Preview, and 3D Preview (Default + Isometric + Bottom)
try {
  for (const lid of [1, 2, 3, 4, 15, 16]) await eda.pcb_Layer.setLayerVisible(lid).catch(() => {});
  await eda.pcb_Layer.selectLayer(1).catch(() => {});
  await eda.pcb_Document.zoomToBoardOutline();
  await sleep(800);
  await saveF('canvas2dPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(pcbTab), RND_DIR + 'v14_1_pcb_2d_canvas.png');

  await eda.pcb_Layer.setLayerVisible(1).catch(() => {});
  await eda.pcb_Layer.setLayerVisible(3).catch(() => {});
  await eda.pcb_Layer.setLayerInvisible(2).catch(() => {});
  await eda.pcb_Layer.setLayerInvisible(4).catch(() => {});
  await eda.pcb_Layer.setLayerInvisible(15).catch(() => {});
  await eda.pcb_Layer.setLayerInvisible(16).catch(() => {});
  await eda.pcb_Layer.selectLayer(1).catch(() => {});
  await eda.pcb_Document.zoomToBoardOutline();
  await sleep(700);
  await saveF('topPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(pcbTab), RND_DIR + 'v14_1_pcb_top.png');

  await eda.pcb_Layer.setLayerInvisible(1).catch(() => {});
  await eda.pcb_Layer.setLayerInvisible(3).catch(() => {});
  await eda.pcb_Layer.setLayerVisible(2).catch(() => {});
  await eda.pcb_Layer.setLayerVisible(4).catch(() => {});
  await eda.pcb_Layer.selectLayer(2).catch(() => {});
  await eda.pcb_Document.zoomToBoardOutline();
  await sleep(700);
  await saveF('botPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(pcbTab), RND_DIR + 'v14_1_pcb_bot.png');

  // Restore all layers visible
  for (const lid of [1, 2, 3, 4, 15, 16]) await eda.pcb_Layer.setLayerVisible(lid).catch(() => {});
} catch (e) {
  exports.renders2dErr = String(e);
}

// 2D Finished Board Preview
try {
  const tab2d = await eda.dmt_EditorControl.openPcb2DPreview(pcbTab);
  if (tab2d) {
    await eda.dmt_EditorControl.waitForDocumentReady?.(tab2d, 30000)?.catch(() => {});
    await eda.dmt_EditorControl.activateDocument?.(tab2d)?.catch(() => {});
    await sleep(3200);
    await saveF('preview2dPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(tab2d), RND_DIR + 'v14_1_pcb_2d_preview.png');
  }
} catch (e) {
  exports.preview2dErr = String(e);
}

// 3D Finished Board Preview (Top/Default + Isometric + Bottom)
try {
  const tab3d = await eda.dmt_EditorControl.openPcb3DPreview(pcbTab);
  if (tab3d) {
    await eda.dmt_EditorControl.waitForDocumentReady?.(tab3d, 30000)?.catch(() => {});
    await eda.dmt_EditorControl.activateDocument?.(tab3d)?.catch(() => {});
    await sleep(6500);
    const rawCam = await eda.pcb_3DPreview.getCamera().catch(() => null);
    const cam0 = rawCam?.message || rawCam;
    await saveF('preview3dOrthoPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(tab3d), RND_DIR + 'v14_1_pcb_3d_top_ortho.png');

    const tgt = cam0?.target || { x: 29 * M, y: 23.75 * M, z: 0 };
    const pos = cam0?.position || { x: 29 * M, y: 23.75 * M, z: 3200 };
    const dist = Math.hypot(pos.x - tgt.x, pos.y - tgt.y, pos.z - tgt.z) || 3200;

    await eda.pcb_3DPreview.setCamera({
      position: { x: tgt.x - dist * 0.24, y: tgt.y - dist * 0.56, z: tgt.z + dist * 0.78 },
      target: tgt,
      up: { x: 0, y: 0, z: 1 },
    }).catch(() => {});
    await sleep(2200);
    await saveF('preview3dIsoPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(tab3d), RND_DIR + 'v14_1_pcb_3d_top_iso.png');

    await eda.pcb_3DPreview.setCamera({
      position: { x: tgt.x + dist * 0.18, y: tgt.y - dist * 0.50, z: tgt.z - dist * 0.84 },
      target: tgt,
      up: { x: 0, y: 1, z: 0 },
    }).catch(() => {});
    await sleep(2200);
    await saveF('preview3dBotPng', await eda.dmt_EditorControl.getCurrentRenderedAreaImage(tab3d), RND_DIR + 'v14_1_pcb_3d_bottom.png');
  }
} catch (e) {
  exports.preview3dErr = String(e);
}

const livePcbComps = pcbComps.map(c => ({
  des: c.getState_Designator(),
  x: r4(c.getState_X()),
  y: r4(c.getState_Y()),
  rot: c.getState_Rotation(),
  layer: c.getState_Layer(),
  fp: c.getState_FootprintName?.() ?? null,
  model3d: c.getState_Model3D?.() ?? null,
}));

return {
  projectUuid: p.uuid,
  projectName: p.friendlyName,
  boardName: b.name,
  schResults,
  repourErr,
  stackup,
  curRuleName,
  curRuleCfg,
  counts: { comps: pcbComps.length, pads: pcbPads.length, lines: pcbLines.length, vias: pcbVias.length, pours: pcbPours.length, texts: pcbTexts.length },
  missing3d,
  ratlineTotal: rl?.total ?? (Array.isArray(rl) ? rl.length : rl),
  drcStrict,
  drcTotal: drcDetail?.totalCount ?? -1,
  drcViolations: drcDetail?.violations || [],
  saveOk,
  exports,
  liveSchComps,
  livePcbComps,
};
