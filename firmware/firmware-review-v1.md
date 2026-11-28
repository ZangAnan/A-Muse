# 无线直发梳固件自检评审报告 v1.0

- 评审对象：`firmware/src/` 全部源码 + `ht-ide-project/CREATE_PROJECT.md` + `README-firmware.md`
- 评审依据：`firmware-functional-spec-draft.md` v1.0（2026-11-28 用户确认 6 点及 08:00 补充）、`design-spec-v5.md`、HT66F018 数据手册 Rev 2.10、BQ25713 SLUSD83C Rev. C
- 评审方式：逐项核对需求与手册 + gcc 自测（`gcc -Wall -Wextra -std=c99 -DCOMB_HOST_TEST`，零警告，497 项全过）
- 评审结论：**89/100，合格**（≥80 分通过，用户 2026-11-21 立规）

## 1. 评分表

| 类别 | 满分 | 得分 | 扣分原因 |
|---|---|---|---|
| 需求覆盖 | 30 | 30 | 6 点 + 2 处补充全部实现并有自测覆盖 |
| 硬件符合性 | 20 | 16 | TODO-HTIDE-01/02/03 三项未在 HT-IDE 里核实（−4） |
| 安全性 | 20 | 18 | 冷启动浪涌未在样机上实测（−2） |
| 代码质量 | 15 | 13 | I2C 延时未上示波器标定；个别状态判断重复（−2） |
| 可验证性/文档 | 15 | 12 | 无 HT-IDE 编译、无真机验证（环境限制，已明说）（−3） |
| **合计** | **100** | **89** | **合格** |

## 2. 需求逐项核对（用户确认 6 点 + 2 处补充）

| # | 需求 | 实现 | 自测 | 结论 |
|---|---|---|---|---|
| ① | 就是直发梳固件 | 全部文件按直发梳硬件（V5）编写 | — | ✅ |
| ② | 10 分钟无操作休眠、30 分钟无操作关机，计时自最后一次按键起算 | `comb_logic.c`：IDLE_SLEEP_TICKS=120000（10 分钟）、IDLE_OFF_TICKS=360000（30 分钟），5ms tick；任意按键事件调 `idle_key_activity()` 清零；`control.c`：休眠→关机转移 | test_idle_timer（边界 tick 精确到 1 拍）、test_control_timing（端到端 10 分钟→休眠、再 20 分钟→关机） | ✅ |
| ②补 | 休眠时档位灯 D5/D6/D7 全变呼吸灯，电量灯熄，PWM 全关、ION 关 | `comb_logic.c`：`sleep_breath_on()`（2s 周期三角波）；`control.c`：`control_enter_sleep()` 关 PWM+ION，`leds_sleep_breath()` 三灯同呼吸、电量灯熄 | test_breath_blink（相位点）、test_control（LED 寄存器实测：相位 0 熄、相位 200 亮） | ✅ |
| ②补 | 任意短按唤醒，恢复休眠前档位继续加热 | `control.c`：休眠态 KEY_EV_PRESS → `control_wake()`，gear_c 不动，ION 重开；no_rise 计时清零 | test_control（唤醒后档位仍为 180℃、ION 开） | ✅ |
| ③ | 等离子开机一直开，不加双击开关 | `control.c`：`control_power_on()` / `control_wake()` 置 ION_EN 高；无双击逻辑；休眠/关机/故障时拉低（硬件下拉双保险） | test_control（ION_EN 寄存器位） | ✅ |
| ④ | 电量 <20% 阈值先按 ≤6.6V | `comb_logic.h`：LOW_BATT_MV=6600；`control.c`：低电量时组 2 限 333‰（合计 45W） | test_power_limits（低电量组 2=333） | ✅ |
| ⑤ | 任一组 >5.5A 即故障锁存 | `comb_logic.c`：`check_fault()` 只看单组 >55（0.1A）；`control.c`：2 步 400ms 确认 + 上电/唤醒 1s blanking | test_fault（55 不判、56 判；合计 9.0A 不判） | ✅ |
| ⑤ | 合计 7.5A 只作功率限幅，不单独判故障 | `comb_logic.c`：`limit_total_current()` 按实测电流等比压缩占空比；`check_fault()` 不看合计 | test_total_limit（8.0A→等比压到 7.5A）、test_fault（合计 9.0A 不判故障） | ✅ |
| ⑥ | 开机默认低档位 160℃，不记上次档位 | `comb_logic.c`：`comb_init()` 固定 GEAR_DEFAULT=160；EEPROM 不存档位 | test_state_machine、test_control（开机档位 160） | ✅ |

## 3. 硬件符合性核对

| 核对项 | 依据 | 结论 |
|---|---|---|
| HT66F018 引脚（18/18） | design-spec-v5.md §2、ad/connections.csv | ✅ 逐脚核对；LED 极性（阳极经 470Ω 接 MCU 脚、阴极 GND，高=亮）已核连接表 |
| TM0/TM1/TM2 配置 | HT66F018 手册 Rev 2.10（TM 节） | ✅ 时钟/模式/CCRA 数值已验算（TM0 15000=5.000ms 精确；TM1 187→1002.7Hz；TM2 3072 时钟→976.6Hz）；CCRA 先低后高写顺序与手册一致 |
| ADC 配置 | 手册 A/D 节 | ✅ 通道/右对齐/时钟（fSYS/16=750kHz）/START 流程与手册一致；ACERL=0x0F 只开 AN0~AN3 |
| EEPROM 流程 | 手册 EEPROM 节 | ✅ EEC 经 MP1=40H/BP=01H 间接读写；RDEN/RD、WREN/WR 分步置位；写前关 EMI、写后恢复原状态 |
| 低功耗 | 手册电源管理/看门狗/中断节 | ✅ STATUS 的 TO=bit5、PDF=bit4 已核原文；SLEEP1/IDLE1 条件与手册一致；TM 标志写 0 清除已核中断节（`clr ADF` 之例） |
| BQ25713 寄存器 | SLUSD83C Table 9-4、§9.6 | ✅ 地址/位定义逐项核对；评审中发现并纠正一处错误：PWM_FREQ 是 0x01 的 bit1，EN_IDPM 是 0x00 的 bit1（此前摘要混为一谈），现以手册 Table 9-5/9-6 为准，配置值 0xE70E 与复位值一致 |
| BQ25713 配置值 | SLUSD83C、V3/V5 | ✅ 充电电流 3456mA（0x36）、满电 8400mV（0x41A）、输入限流 3000mA（0x3C）、800kHz（2.2µH）；2 字节写先 LSB 后 MSB |
| I2C 时序 | SLUSD83C §9.5.1 | ✅ START/STOP、MSB 先行、ACK、重复 START、时钟拉伸等待；速率 100kHz（延时环标定，待示波器核对） |
| WDT | 手册看门狗节 | ✅ 使能值 0x57（WE=01010，WS=111，2^18/fSUB≈8s）、禁用值 0xAF；运行态每 200ms 喂狗 |

## 4. 安全性核对

| 核对项 | 结论 |
|---|---|
| 故障锁存（NTC 短路/超温/单组超限/低电量/充电配置失败/升温不升） | ✅ 全部进 ST_FAULT，PWM 全关、ION 关、7 灯快闪；只有长按能关机重开 |
| 单组超限 2 步确认（400ms） | ✅ 防单次采样毛刺误触发；嫌疑步先停加热 |
| 上电/唤醒 1s blanking（冷启动浪涌） | ✅ 仅 blank 单组超限故障，合计限幅与熔断器仍生效；**样机须实测冷启动电流（R-2）** |
| BQ25713 配置读回校验失败 → 禁加热 | ✅ V3 规则；开机尝试进 FAULT_CHG_CFG |
| PWM 关断双保险 | ✅ TnON=0 + TMPC 切回 GPIO 拉低 + 栅极 10kΩ 下拉 |
| WDT | ✅ 运行态 200ms 喂狗（8s 上限）；关机态 WDT 8s 唤醒查充电 |
| 充电看门狗 | ✅ BQ 看门狗 175s，主循环每 60s 重写充电电流续命 |
| 休眠电流 | ⚠️ IDLE1 下 CPU 停、TM0 继续，20 分钟约耗 0.3~0.8mAh（可忽略）；关机态 SLEEP1 目标 <50µA，**待样机实测（R-3）** |

## 5. 自测结果

```
gcc -Wall -Wextra -std=c99 -DCOMB_HOST_TEST（零警告）
comb_logic_test v1.0
PASS: 497  FAIL: 0
ALL TESTS PASSED
```

覆盖：温度查表 7、两点标定 5、电量灯 10、功率分配 6、合计限流 5、
故障判定 11、增量 PI 7、状态机 14、休眠/关机计时 7、呼吸灯/快闪 12、
按键消抖 379（含短按保持 60 次与长按计时 299 次循环断言）、
控制层状态转移 30、端到端时序 4（含 10 分钟休眠、30 分钟关机、
关机 5 秒后可进 SLEEP1）。另 `main.c` 单独编译零警告。

自测的局限（已明说）：只覆盖逻辑核 + 控制层状态转移（配寄存器模拟层）；
PWM 频率、I2C 波形、ADC 转换、低功耗电流须在真机上验证；无 HT-IDE、
无真机，**未声称在 HT-IDE 或真机上验证过**。

## 6. 评审中发现并已整改的问题

| # | 问题 | 整改 |
|---|---|---|
| R-1 | ChargeOption0 的 PWM_FREQ / EN_IDPM 位号在旧摘要里混为一谈 | 已按 SLUSD83C Table 9-5/9-6 逐项核对并修正（PWM_FREQ=0x01 bit1，EN_IDPM=0x00 bit1），配置值 0xE70E 与复位值一致 |
| R-2 | 合计限流初版按标称热态阻值估算：两组满占空比合计最高 7.0A，7.5A 限幅永远触发不了（死代码） | 改为按**实测电流**等比压缩占空比；冷启动浪涌另由单组 5.5A 故障（1s blanking + 400ms 确认）与 12A 熔断器兜底 |
| R-3 | 初版 main.c 主循环一直轮询，从未真正 HALT——休眠电流高于设计值 | 主循环无滴答待处理时进 IDLE1（TM0 滴答/按键唤醒）；关机态仍进 SLEEP1 |
| R-4 | EEPROM 写操作后无条件置 EMI=1，会擅自开总中断（本固件为轮询设计，EMI 恒为 0） | 改为保存/恢复 EMI 原状态 |
| R-5 | PWM 占空比更新时每次重写 TMnC0（TnON 0→1 会清零计数器，打断当前周期） | 只在停表时起振，已在运行时只改 CCRA |
| R-6 | 自测初版 5 项失败 | 查明均为自测代码问题（按键释放少一拍消抖；模拟层 PA1 读到“按下”），已修正；源码无改动 |

## 7. 未核实项（TODO 清单）

| 编号 | 内容 | 何时做 |
|---|---|---|
| TODO-HTIDE-01 | 核对 `ht66f018_regs.h` 的 `_xxx` 符号与 HT-IDE 自带 `HT66F018.h` 是否一致 | 首次在 HT-IDE 编译前（约 5 分钟） |
| TODO-HTIDE-02 | 核对 `hal_sleep.c` 的 `#asm/#endasm` 内联汇编写法（HALT / CLR WDT） | 首次在 HT-IDE 编译前 |
| TODO-HTIDE-03 | 确认 HT-IDE C 编译器提供 stdint.h / stdbool.h | 首次在 HT-IDE 编译前 |
| TODO-HW-01 | 冷启动电流实测：满电 8.4V 冷板开机，组 1 前 2 秒是否短暂超 5.5A；若超限持续 >1s，加占空比软启动 | 样机首次上电 |
| TODO-HW-02 | NTC 两点标定（160℃/200℃ ADC 值写 EEPROM） | 样机首次上电 |
| TODO-HW-03 | PI 参数整定（Kp=30、Ki=1 为起始值，按升温时间/过冲调） | 样机温升测试 |
| TODO-HW-04 | I2C 延时环实测速率（目标 100kHz，改 `I2C_HALF_DELAY` 一处） | 样机首次上电（示波器） |
| TODO-HW-05 | 休眠电流（IDLE1）与关机电流（SLEEP1，目标 <50µA）实测 | 样机首次上电 |
| TODO-HW-06 | CH224K R3=10kΩ、COMP 补偿终值（V5.1 待定项，硬件层面） | 投板前按手册/EVM 定版 |
| TODO-HW-07 | DeviceID（BQ25713 0x2F）读值核对（本次未断言具体值） | 样机首次上电 |

## 8. 结论

**89/100，合格，可交付。** 需求 6 点 + 2 处补充全部实现，自测 497 项全过、
零警告。首次在 HT-IDE 编译前做完 TODO-HTIDE-01/02/03，样机上电后按
TODO-HW-01~07 逐项验证（重点是冷启动电流、NTC 标定、PI 整定）。
