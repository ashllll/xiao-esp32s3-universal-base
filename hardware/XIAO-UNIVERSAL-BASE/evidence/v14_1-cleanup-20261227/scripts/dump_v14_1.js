// Dump full geometry + netlist + DRC + high-res A4 PNGs for 1_PWR and 2_MCU of v14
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
const PAGES = [
  { name: '1_PWR', uuid: '20d6ffaab99fe4d5' },
  { name: '2_MCU', uuid: 'de9c3c9860f8f0c5' },
];
const OUT_DIR = (typeof __CLI__ !== 'undefined' && __CLI__?.args?.outDir) || '<REPO_ROOT>/hardware/XIAO-UNIVERSAL-BASE/evidence/v14_1-cleanup-20261227/renders/';

await eda.sch_Document.waitForAllDocsConsistent();
const result = { projectUuid: PROJECT_ID, schName: SCH_NAME, pages: {} };

for (const pg of PAGES) {
  const tabId = await eda.dmt_EditorControl.openDocument(pg.uuid);
  if (!tabId || !(await eda.dmt_EditorControl.waitForDocumentReady(tabId))) {
    throw new Error('Failed to open/ready ' + pg.name);
  }
  const pageInfo = await eda.dmt_Schematic.getSchematicPageInfo(pg.uuid);
  const comps = await eda.sch_PrimitiveComponent.getAll();
  const wires = await eda.sch_PrimitiveWire.getAll();
  const texts = await eda.sch_PrimitiveText.getAll();
  const rects = await eda.sch_PrimitiveRectangle.getAll();
  const attrs = await eda.sch_PrimitiveAttribute.getAll();

  const compList = [];
  for (const c of comps) {
    const id = c.getState_PrimitiveId();
    const type = c.getState_ComponentType();
    if (type === 'sheet') continue;
    const bbox = await eda.sch_Primitive.getPrimitivesBBox([id]);
    const plist = await eda.sch_PrimitiveComponent.getAllPinsByPrimitiveId(id);
    const pins = (plist || []).map(p => ({
      num: String(p.getState_PinNumber()),
      name: p.getState_PinName(),
      x: p.getState_X(),
      y: p.getState_Y(),
      nc: p.getState_NoConnected ? p.getState_NoConnected() : false,
    }));
    compList.push({
      id, type,
      designator: c.getState_Designator ? c.getState_Designator() : null,
      name: c.getState_Name ? c.getState_Name() : null,
      net: c.getState_Net ? c.getState_Net() : null,
      x: c.getState_X(), y: c.getState_Y(),
      rot: c.getState_Rotation(), mirror: c.getState_Mirror(),
      otherProperty: c.getState_OtherProperty ? c.getState_OtherProperty() : {},
      bbox, pins,
    });
  }

  const wireList = wires.map(w => ({
    id: w.getState_PrimitiveId(),
    net: w.getState_Net ? w.getState_Net() : null,
    line: w.getState_Line(),
  }));

  const textList = [];
  for (const t of texts) {
    const id = t.getState_PrimitiveId();
    textList.push({
      id, content: t.getState_Content(),
      x: t.getState_X(), y: t.getState_Y(),
      bbox: await eda.sch_Primitive.getPrimitivesBBox([id]),
    });
  }

  const rectList = rects.map(r => ({
    id: r.getState_PrimitiveId(),
    x: r.getState_TopLeftX(), y: r.getState_TopLeftY(),
    w: r.getState_Width(), h: r.getState_Height(),
  }));

  const visAttrs = [];
  for (const a of attrs) {
    const showKey = a.getState_KeyVisible ? a.getState_KeyVisible() : false;
    const showVal = a.getState_ValueVisible ? a.getState_ValueVisible() : false;
    if (!showKey && !showVal) continue;
    const key = a.getState_Key();
    if (key === 'Pin Name' || key === 'Pin Number') continue;
    const id = a.getState_PrimitiveId();
    visAttrs.push({
      id, parentId: a.getState_ParentPrimitiveId(), key, val: a.getState_Value(),
      x: a.getState_X(), y: a.getState_Y(),
      bbox: await eda.sch_Primitive.getPrimitivesBBox([id]),
    });
  }

  let pngSaved = false;
  const rr = await eda.sch_Document.renderRegion({
    projectId: PROJECT_ID, schematicName: SCH_NAME, pageName: pg.name,
    region: { minX: 0, minY: 0, maxX: 1170, maxY: 825 },
    width: 2800, format: 'png',
  });
  if (rr?.ok && rr.value) {
    pngSaved = !!(await eda.sys_FileSystem.saveFileToFileSystem(OUT_DIR + `v14_1-${pg.name}-render.png`, rr.value));
  }

  result.pages[pg.name] = {
    uuid: pg.uuid, titleBlockData: pageInfo?.titleBlockData,
    comps: compList, wires: wireList, texts: textList, rects: rectList, visAttrs, pngSaved,
  };
}

result.netlist = await eda.sch_Netlist.getNetlist();
result.drc = await eda.sch_Drc.check(true, false, true);
return result;
