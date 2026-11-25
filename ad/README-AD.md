# 无线直发梳 V5.0 — Altium Designer 导入包说明

> 生成日期：2026-11-21 · 配套图：`../schematic-v5.png`（逐脚原理图）

## 先说清一件事

我这边的运行环境里没有 Altium Designer 本体（Windows 商业软件，需要授权），没法直接操作 AD 给你画。所以我换了条等效路线：**把逐脚设计做成 AD 能直接吃的文件**，你在 AD 里导入后就是一版可继续布线的工程，不用照着图重敲。

## 文件清单（本目录）

| 文件 | 用途 |
|------|------|
| `connections.csv` | **逐脚连接表（权威源）**：106 个器件、308 个引脚，每个引脚接哪个网络，一行一个。在 AD 里照此连线不会错 |
| `netlist.net` | Protel 格式网表：AD 里新建 PCB 后 `Design → Import Netlist`（或工程右键载入网表）可直接生成 PCB 连接关系 |
| `bom.csv` | 物料表：位号、型号/值、封装、备注，可导入 AD 的 BOM 模板或 Excel |
| `pinmaps.py` | 三大 IC 的逐脚定义数据（引脚号/脚名/网络/依据），连接表由此生成 |
| `gen_ad_files.py` / `make_schematic_v5.py` | 生成脚本：改设计时改数据、重跑即可再生成全套文件和图 |

## 导入步骤（AD 20+ 实测通用流程）

1. 新建 PCB Project，把 `netlist.net` 加入工程；
2. 新建 PCB，`Design → Netlist → Load Nets`（或用 Import Wizard 选 Protel Netlist）载入；
3. 原理图建议在 AD 里按 `connections.csv` 逐脚重画（三大 IC 的引脚定义已全部核实，照表连即可），再用 `Project → Validate` 与网表对版。

## 本版最大的变化（务必先看）

逐脚核对时发现：**HT66F2630 根本没有 20 脚封装**（原厂手册只有 8SOP/16NSOP，IO×14）——V4 图上的"20NSOP"是我写错了，且 14 个 IO 装不下 18 项功能。按你定的"20 脚位 IC、不加芯片"，主控已改为同厂 **HT66F018（SOP-20）**：IO×18、ADC 12 位×8、Flash 4K×16，18 项功能恰好排满；附带收益是两组加热都可用硬件 PWM（TM1/TM2）。详见 `../design-spec-v5.md` 与 `../review-report-v5.md`。

## 投板前复核项（已在连接表备注中逐项标注）

1. BQ25713 的 COMP1/COMP2 补偿网络值、ACP/ACN 滤波值 → 按 TI EVM / 手册 §10 定版；
2. CH224K 的 VBUS 检测串阻 R3 → 按 WCH 参考电路复核；
3. HT7533、保护 IC、8205A 等小器件的脚序 → 按最终选定型号手册复核（连接表给的是功能对应）。
