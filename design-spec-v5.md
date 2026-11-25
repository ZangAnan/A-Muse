# 无线直发梳 — 硬件设计说明 V5.0（逐脚定版 / AD 版）

> 角色：高级硬件工程师方案输出 · 日期：2026-11-21
> 配套文件：`schematic-v5.png`、`ad/` 导入包（`connections.csv` 逐脚连接表、`netlist.net`、`bom.csv`、`README-AD.md`）、`review-report-v5.md`
> 本版性质：方案级 → **逐脚级**。三大 IC 的每个引脚均按原厂数据手册核实后定版连接。
> 状态：复评 86/100（见评审报告），可进入 AD 原理图重画 + PCB Layout。

## 1. 重大更正：主控选型（必须先说）

逐脚核对 HT66F2630 原厂手册（V1.20）时发现：

- **HT66F2630 只有 8-pin SOP 与 16-pin NSOP 两种封装，IO 共 14 个**（PA0~PA7 + PB0~PB5，其中 AN0~AN3 固定在 PA0~PA3）。**不存在 20 脚版本**——V4.0 图与说明中"HT66F2630 20NSOP、IO×18"的写法是错误的，且 14 个 IO 无论如何装不下本机 18 项功能（4 路 ADC + 14 路数字）。这是 V4 评审的漏检，本版正式更正并致歉。
- 按用户定版原则（20 脚位 IC、不加扩展芯片、合泰方案），主控改为同厂 **HT66F018（SOP-20）**：
  - IO×18、12 位 ADC×8 通道、Flash 4K×16、RAM 192×8、EEPROM 64×8、比较器、LVD/LVR、WDT，工作电压 2.2~5.5V（3.3V 系统用 HIRC 12MHz）；
  - 立创有售（SOP-20），属合泰小家电常用料，工具链与 HT66F2630 相同（e-Writer/HT-IDE3000 系）。
- **附带收益**：HT66F018 有 TP0/TP1/TP2 三路定时器输出，本设计用 TP1（PA7）驱动加热组 1、TP2（PB3）驱动加热组 2——**两组加热均为硬件 PWM**，V3 起挂账的"组 2 软件 PWM 时序风险"就此消除。软件 I2C 保持不变（该型号无硬件 I2C）。

## 2. HT66F018 逐脚分配（SOP-20，18/18 排满）

| 脚 | 引脚 | 网络 | 说明 |
|----|------|------|------|
| 1 | VSS/AVSS | GND | |
| 2 | PC0/OSC1 | LED1 | 电量 D1；配置位关 HXT 后作 GPIO |
| 3 | PC1/OSC2 | LED2 | 电量 D2 |
| 4 | PC2 | LED3 | 电量 D3 |
| 5 | PA0/TP0/ICPDA | LED4 | 电量 D4；与 ICP 数据共用（见 §5） |
| 6 | PA1 | KEY | 按键，内部上拉 + PA 唤醒，100nF 去抖 |
| 7 | PA2/ICPCK | LED5 | 档位 D5（160℃）；与 ICP 时钟共用 |
| 8 | PA3/CX | LED6 | 档位 D6（180℃） |
| 9 | PB6/C+ | NTC_PWR | Q3 栅极（NTC 采样电源开关） |
| 10 | PB5/C− | LED7 | 档位 D7（200℃） |
| 11 | PB4/CLO | ION_EN | 等离子开关 Q4 |
| 12 | PB3/TP2 | PWM_HEAT2 | TM2 硬件 PWM → 组 2 |
| 13 | PA7/TP1 | PWM_HEAT1 | TM1 硬件 PWM → 组 1 |
| 14 | PA6/AN5 | I2C_SCL | 软件 I2C 时钟 |
| 15 | PA5/AN4/VREF | I2C_SDA | 软件 I2C 数据（ADC 参考用 VDD） |
| 16 | PA4/AN3 | HEAT_I2 | AN3：组 2 电流（1kΩ + 10nF 入脚） |
| 17 | PB2/AN2 | HEAT_I1 | AN2：组 1 电流（1kΩ + 10nF 入脚） |
| 18 | PB1/AN1 | VBAT_SENSE | AN1：SYS 分压 200k/100k |
| 19 | PB0/AN0 | NTC_SENSE | AN0：NTC 分压节点 |
| 20 | VDD/AVDD | +3V3 | 0.1µF + 10µF 去耦 |

配置位要点：HIRC 12MHz、LVD/LVR 使能、WDT 使能、PC0/PC1 设为 GPIO（不启用 HXT）、PB0 不启用 LXT。

## 3. BQ25713 逐脚定版要点（WQFN-32）

完整逐脚见 `ad/connections.csv`，关键定版值：

- **电芯数**：CELL_BATPRESZ（18 脚）由 REGN 分压 30kΩ/20kΩ = 40%·VDDA → 2S（手册 Table 9-1）；该脚禁止挂电容。
- **输入限流**：ILIM_HIZ（6 脚）由 REGN 分压 17kΩ/10kΩ ≈ 2.22V → 按 V=1+40·I·RAC（RAC=10mΩ）得 ≈3.0A，与 I2C 寄存器 3.0A 取小一致。
- **IADPT**（8 脚）：137kΩ 对地 + 100pF，对应 2.2µH 电感（手册 Table 7-1）。
- **自举**：BTST1/BTST2 各 0.047µF 至 SW1/SW2；REGN 3.3µF；VDDA 经 10Ω 自 REGN 取电 + 1µF。
- **VBUS 脚**（1 脚）：经 1Ω + 0.47µF 自 VBUS_CHG 滤波接入（手册推荐的输入低通）。
- **采样**：RAC 10mΩ（输入）、RSR 10mΩ/2W（电池，须耐 7A 放电电流，2512 封装）；SRP/SRN 各 0.1µF 对地 + 0.1µF 差分；ACP/ACN 串阻与差分电容按手册 §10（投板前复核，连接表已标注 TBD）。
- **功率桥**：Q6~Q9 为 30V NMOS（Rds(on)≤10mΩ 级，SO-8）；L1 2.2µH（Isat≥8A）；Q5 为 P 沟 BATFET（BATDRV 驱动），串在 RSR 与电池之间。
- **未用脚处理**：IBAT/PSYS/PROCHOT/CMPOUT 悬空（手册允许），CMPIN 接地，OTG/VAP 经 10kΩ 下拉禁用，CHRG_OK 经 10kΩ 上拉留测试点（不占 MCU 脚，状态仍以 I2C 回读为准）。
- **COMP1/COMP2**：串联 RC 补偿网络，数值按 TI EVM 定版（投板前复核项）。

## 4. CH224K 逐脚定版要点（ESSOP-10）

- VDD（1 脚）：经 510Ω/1206 自 VBUS_15V 串联供电（内部并联稳压 3.3V，510Ω 使最坏吸收电流 <30mA），1µF 对地。
- CFG1（2 脚）：56kΩ 对地 → 固定请求 15V；CFG2（3 脚）、CFG3（9 脚）悬空（单电阻模式，手册 §5.2.1）。
- DP/DM（4/5 脚）接 Type-C D+/D−（保留 BC1.2 等协议）；CC1/CC2（6/7 脚）直连；VBUS（8 脚）经 10kΩ 接 VBUS_15V 做电压检测（阻值按 WCH 参考电路投板前复核）；PG（10 脚）10kΩ 上拉 +3V3 留测试点；EP 接地。

## 5. 生产注意：ICP 与 LED 共用

ICPDA（5 脚）/ICPCK（7 脚）分别与 LED4/LED5 共用（各串 470Ω 限流）。e-Writer 在线烧录时 LED 支路是负载，一般可驱动；量产稳妥做法二选一：①先烧录后贴片（或该两支路留到烧录后焊接）；②烧录治具用强驱动档。须写入产测工单。

## 6. 其余部分（与 V4 一致，逐脚落位）

- 加热母线：SYS → TF1 热熔断 → TS1 温控器 → HEAT_BUS（两组共用）；Q1/Q2 栅极各 100Ω 串阻 + 10kΩ 下拉；采样电阻 10mΩ/2512，采样经 1kΩ + 10nF 入 ADC。
- NTC：Q3（AO3401 同类 P-MOS）开关供电，栅极另加 100kΩ 上拉保证 MCU 高阻时默认关断；下臂 100Ω 1%。
- 等离子：F2 0.5A 自恢复 → HV1 模块；Q4（AO3400）低边开关，栅极 10kΩ 下拉。
- 保护：U5 2S 保护 IC（带均衡）+ Q10 双 NMOS（8205A 同类）串于电池负极通路；F1 12A 在电池正极引出线。
- LDO：HT7533，SYS → +3V3，输入/输出各 10µF + 输出 0.1µF。

## 7. 遗留与复核清单

1. TBD 三处（COMP 补偿、ACP/ACN 滤波、CH224K VBUS 串阻）——投板前按手册/EVM 定版；
2. TF1/TS1 动作温度、升温时间、等离子干扰量——样机热测试；
3. 小器件（HT7533/U5/Q10/U6）脚序——按最终选型手册复核（连接表为功能对应）。
