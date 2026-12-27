# 007 · 3D 复刻 PCB：用官方 3D 导出而不是 2D 拼方块，SolidCraft 导入 OBJ 有解析坑

- **症状**：用 EasyEDA 2D dump 的坐标+封装名尺寸拼方块做出的第一版“白膜”被用户直接否决；连接器/顶针尺寸靠猜会错（J_BAT 猜 4.9×5.5×4.5，实测 7.59×8.0×5.48；pogo 猜 Ø1.2×9.63，实测 Ø1.5、总长 10.57）；导入 SolidCraft 后按材质拆分面数对不上或段为空；batch 整批回滚。
- **根因**：
  1. 器件真实外形已在 EasyEDA 绑定的 3D 库里，2D 数据只有焊盘坐标与封装名；拍脑袋估尺寸必然偏。
  2. EasyEDA 导出的 OBJ 不是常规“每段局部索引”：顶点/法线索引是全文件**全局累积池**（只有第一段看起来像局部索引），一条 `f` 行是一个面，按段累积成大 n-gon 会错；Python `faces.append(cur)` 后 `cur.clear()` 是 aliasing，会清空已存面。
  3. SolidCraft `appearance.assign` 的 `pbr` 必须同时给 `metallic` + `roughness` + `dielectric_ior`，缺一整个 batch 回滚；`expect` 写在路径 JSON 文件里可能不生效；`save_as`/batch path 受白名单目录限制；edge/fillet 选择点不接受表达式。
- **解法**：
  1. 视觉复刻第一版就用官方 `easyeda pcb export-3d`（`--elements "Component Model,Silkscreen"`）；STEP 46MB 超出传输限制被拒则改 `--format obj`（约 2.3MB，94,055 面、20 种材质）；尺寸从导出 mesh 实测，不靠猜。
  2. SolidCraft 用 `file.insert_mesh` 导入；按全局顶点/法线池解析 OBJ，按 `usemtl` 分组后每段去重重编号导出；每个 `f` 行独立收集，append 用 `list(cur_face)` 副本；核对拆分总面数与源完全一致（94055=94055），各段 bbox 对照元件位置识别（pogo/母座/板框/丝印/part_8 灰色碎片）。
  3. 按材质逐段 `appearance.assign` 上色（阻焊绿、黑塑胶、金针、米色座体等），金属件带 PBR 参数；构建后独立 `measure`/bbox 复核，batch `expect` 不可当唯一验证。
  4. 细节版是网格实体不可参数化；参数化版保留作尺寸参考但必须逐焊盘核对开孔：本项目 72 个 THT 孔 = 10 个 pogo Ø0.9 + 48 个排针 Ø1.1 + 14 个母座 Ø1.0，曾只切 10 个漏 62，补齐后 213 步/133 实体/体积 6053.57 mm³ 与解析值一致。
  5. 交付时明说边界：细节版为网格实体（不可参数化编辑）、板色采用阻焊绿（导出原色橄榄绿）、XIAO 模块未建模；白膜只能当尺寸参考，不是交付物。
- **验证**：拆分总面数 94,055 与源一致；20 个材质段 bbox 逐一与元件位置吻合；细节版网格 72/72 THT 孔逐 pad 验证；参数化版重建后体积与解析值一致；独立脚本按源数据重算每实体对比（±0.005mm）。
- **已固化到**：tarpon `AGENTS.md`「SolidCraft × EasyEDA 3D 复刻（做对的/犯过的错）」、磁盘模型 `xiao_esp32-底座/XIAO_扩展底板_v9_细节版.sc` 与 `XIAO_扩展底板_v9.sc`；本条 practices。
- **首次/复发**：2026-12-20，1 次；tarpon 会话内修正 2 轮（白膜 → 官方细节版；参数化漏 62 孔）。凡“复刻/可视化复刻”类需求，第一版就上真实几何+颜色。
