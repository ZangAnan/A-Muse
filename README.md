# 无线直发梳硬件研发项目

2S 21700 电池供电的无线直发梳：USB-C PD 快充、双 MCH 加热片、合泰 MCU 控温。

## 当前版本：V5.0

- 充电：65W PD 适配器 → CH224K（固定请求 15V）+ BQ25713（NVDC 升降压，边充边用）
- 加热：双组 MCH——组 1 主加热（热态 1.8Ω，满电 39.2W），组 2 辅助（热态 3.6Ω，固件限 15W）；不插电只开组 1，插电双组齐开
- 电池：2S 21700，5000mAh/节，约 37Wh
- 控温：10K NTC（B3950），三档 160/180/200℃；单按键；等离子发生器
- 主控：合泰 HT66F018（SOP-20，IO×18，逐脚排满，零余量）
- 自检评审：V5.0 复评 86/100（≥80 合格）

## 目录

| 路径 | 内容 |
|---|---|
| `design-spec-v1.md` ~ `design-spec-v5.md` | 各版本设计说明（V5 为当前版） |
| `review-report-v3.md` ~ `review-report-v5.md` | 各版本自检评审报告 |
| `v5.1-tbd-resolution.md` | V5.1 三处待定项的定版方案（待确认后应用） |
| `pcb-layout-guide-v5.md` | PCB Layout 指南（V5） |
| `ad/` | AD 可导入包：逐脚连接表 `connections.csv`（106 器件/308 脚，唯一权威引脚来源）、Protel 网表 `netlist.net`、BOM `bom.csv`、生成脚本 |
| `kicad/` | KiCad 7 工程（`wireless_comb.kicad_sch`）及导出的原理图 PDF |
| `schematic-v1.svg` ~ `schematic-v5.svg` | 各版本原理图渲染图 |
| `make_schematic*.py` | 原理图渲染脚本（V1~V4） |

## 注意事项

- **引脚/位号以 `ad/connections.csv` 为准**，不要凭记忆写；改版前对照原厂 Datasheet 逐脚核实。
- 交付前自检评审，评分 ≥80 才算过；低于 80 整改后重新评审。
- V5.1 的三处定版值（ACP/ACN 滤波、COMP 补偿、CH224K VBUS 串阻）见 `v5.1-tbd-resolution.md`，确认后应用到生成器并重新生成文件。

## 版本历史

- V1.0：单 MCH、IP2326 充电、HT66F2630
- V2.0：65W PD、双 MCH、边充边用、IP2368（后弃用）
- V3.0：组 2 限 15W、CH224K + BQ25713、15V 固定档
- V4.0：等离子发生器；含一处错误（HT66F2630 无 20 脚封装）
- V5.0：换 HT66F018（SOP-20）逐脚定版，双路硬件 PWM
