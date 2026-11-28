# 无线直发梳固件 README（v1.0）

HT66F018（SOP-20）固件，需求见 `firmware-functional-spec-draft.md` v1.0
（2026-11-28 用户确认 6 点及 08:00 补充），硬件定版见 `../design-spec-v5.md`。

## 文件清单

| 文件 | 说明 |
|---|---|
| `src/main.c` | 主程序：初始化、唤醒原因判断、主循环（5ms 滴答 + IDLE1/SLEEP1） |
| `src/comb_logic.h/.c` | 可移植逻辑核：温度查表、电量灯、功率分配、故障判定、增量 PI、休眠/关机计时、呼吸灯、状态机 |
| `src/key.h/.c` | 按键消抖（20ms）、短按/长按（1.5s） |
| `src/control.h/.c` | 应用控制层：状态机编排、LED 显示、充电器轮询、故障锁存 |
| `src/hal_gpio.h/.c` | GPIO：LED/按键/NTC_PWR/ION_EN，方向/上拉/ACERL |
| `src/hal_adc.h/.c` | ADC：NTC（上电-采样-断电）、VBAT、电组电流 |
| `src/hal_pwm.h/.c` | TM0 5ms 滴答、TM1/TM2 两路硬件 PWM（~1kHz） |
| `src/hal_i2c.h/.c` | 软件 I2C 主机（PA6/PA5，100kHz，支持时钟拉伸） |
| `src/hal_eeprom.h/.c` | EEPROM：NTC 两点标定（0x00~0x04） |
| `src/hal_sleep.h/.c` | 低功耗：IDLE1 休眠、SLEEP1 关机、WDT 8s 唤醒、唤醒原因 |
| `src/bq25713.h/.c` | BQ25713 充电管理：配置 + 读回校验 + 状态读取 + 60s 看门狗续命 |
| `src/ht66f018_regs.h` | 寄存器映射（手册 Rev 2.10 为准；含 TODO-HTIDE-01/02/03） |
| `src/regs_sim.c` | gcc 自测用寄存器模拟层（目标构建不编译） |
| `src/comb_logic_test.c` | gcc 自测（497 项，零警告、全通过，见下） |
| `ht-ide-project/CREATE_PROJECT.md` | 在 HT-IDE3000 里新建工程的步骤 |
| `firmware-review-v1.md` | 交付前自检评审报告（89/100，合格） |
| `../firmware-logic-skeleton.c` | 旧骨架（已被 `src/comb_logic.*` 取代，仅留作参考，不再维护） |

## 在 Windows 的 HT-IDE 里编译出 .hex

1. 按 `ht-ide-project/CREATE_PROJECT.md` 新建工程、加入 `src/` 下的源文件
   （不加 `regs_sim.c`、`comb_logic_test.c`）。
2. 先做 TODO-HTIDE-01/02/03 三项核对（寄存器头文件符号、HALT/CLR WDT
   内联汇编写法、stdint/stdbool 头文件），再编译。
3. Build → 目标零警告；生成的 `.hex` 在工程输出目录。

## .hex 转 .bin

HT66F018 的 `.hex` 是 Intel HEX 格式，转 `.bin` 的办法（任选其一）：

- **方法 A（推荐，Windows 免装）**：用合泰烧录工具（e-Link / ICP 工具）
  直接烧 `.hex`，不需要转 `.bin`——量产烧录本来就用 `.hex`。
- **方法 B（需要 .bin 时）**：在 Windows 上用 `arm-none-eabi-objcopy`
  没有 ARM 工具链时改用 Python：
  ```bat
  pip install intelhex
  python -m intelhex2bin firmware.hex firmware.bin
  ```
  或用在线/离线 HEX→BIN 工具；转完核对 `.bin` 大小应为 Flash 占用
  （HT66F018 Flash 4K×16 位，即 8KB 以内；`.bin` 长度按最高地址对齐，
  尾部空缺填 0xFF）。
- **方法 C（Linux 本机）**：`objcopy -I ihex -O binary firmware.hex firmware.bin`
  （`binutils` 自带；但注意：Linux 上没有 HT-IDE，编不出 `.hex`，
  转 `.bin` 的前提是先在 Windows 编出 `.hex` 再拷回来）。

> 本机（Linux VM）无 HT-IDE、无真机，**没有验证过 HT-IDE 编译与烧录**；
> 上面步骤只在 Windows + HT-IDE3000 下走通才算数。

## Linux 自测（逻辑核，gcc）

```bash
cd firmware/src
gcc -Wall -Wextra -std=c99 -DCOMB_HOST_TEST -o /tmp/comb_logic_test \
    comb_logic.c key.c comb_logic_test.c regs_sim.c \
    hal_gpio.c hal_adc.c hal_pwm.c hal_i2c.c hal_eeprom.c hal_sleep.c \
    bq25713.c control.c
/tmp/comb_logic_test
# 要求：零警告，PASS 497 / FAIL 0，ALL TESTS PASSED
```

自测只覆盖逻辑核 + 控制层状态转移（配寄存器模拟层）；HAL 的时序
（PWM 频率、I2C 波形、ADC 转换）与低功耗电流须在真机上验证。

## 需求实现对照（用户确认 6 点 + 补充）

| # | 需求 | 实现位置 |
|---|---|---|
| ① | 就是直发梳固件 | 全部文件 |
| ② | 10 分钟无操作休眠、30 分钟无操作关机（计时自最后一次按键起算） | `comb_logic.c`（IDLE_SLEEP_TICKS=120000、IDLE_OFF_TICKS=360000，5ms tick）、`control.c`（休眠/关机转移） |
| ②补 | 休眠时档位灯 D5/D6/D7 全变呼吸灯，电量灯熄，PWM 全关、ION 关；任意短按唤醒恢复休眠前档位 | `comb_logic.c`（sleep_breath_on，2s 周期）、`control.c`（control_enter_sleep / control_wake / leds_sleep_breath） |
| ③ | 等离子开机一直开，不加双击开关 | `control.c`（control_power_on / control_wake 置 ION_EN 高；无双击逻辑） |
| ④ | 电量 <20% 阈值先按 ≤6.6V | `comb_logic.h`（LOW_BATT_MV=6600）、`control.c`（low_batt → 组 2 限 333‰，合计 45W） |
| ⑤ | 任一组 >5.5A 即故障锁存；合计 7.5A 只作功率限幅 | `comb_logic.c`（check_fault 只看单组；limit_total_current 按实测电流等比压缩）、`control.c`（2 步 400ms 确认 + 上电 1s blanking） |
| ⑥ | 开机默认低档位 160℃，不记上次档位 | `comb_logic.c`（comb_init 固定 GEAR_DEFAULT=160；EEPROM 不存档位） |

## 首次上电检查（样机必做）

1. **BQ25713 认片**：上电后读 ManufacturerID 应为 0x0040，配置读回与
   写入一致；否则固件进 FAULT_CHG_CFG（7 灯快闪），禁加热——这是 V3
   安全规则，不是 bug。先查 I2C 波形与上拉 R17/R18。
2. **NTC 两点标定**：把热板分别稳定在 160℃ 与 200℃，读 NTC 的 ADC 值，
   用 `hal_eeprom_write_cal(adc160, adc200)` 写入 EEPROM（0x00~0x04，
   标志 0xA5）；无有效标定时固件用默认值 1576/2345。
3. **冷启动电流实测**：满电 8.4V 冷板开机，示波器/电流探头看组 1 电流
   前 2 秒是否短暂超 5.5A。固件有 1s blanking + 400ms 两步确认，若实测
   超限持续 >1s，应加占空比软启动（见评审报告 R-2）。
4. **PI 参数整定**：当前 Kp=30‰/℃、Ki=1‰/℃·步是起始值。实测升温时间
   与 160/180/200℃ 三档过冲：过冲大则降 Kp、升温慢则升 Kp；稳态误差
   大则升 Ki（每次改一半，单变量）。
5. **休眠/关机实测**：10 分钟进休眠（档位灯呼吸、电量灯熄、停加热）、
   短按唤醒恢复原档位、30 分钟关机（长按 1.5s 才能重开）；关机态电流
   目标 <50µA（不含保护板自耗）。
6. **充电**：65W PD 适配器插电，15V 档请求（CH224K 56kΩ），边充边用
   55W 升温，SOC<20% 时合计限 45W；60s 看门狗续命不断充。
7. **等离子**：开机默认开，关机/复位/休眠时关（硬件下拉 + 固件拉低双保险）。

## 已知未验证项（TODO 清单）

见 `firmware-review-v1.md` 的 TODO 表。最关键的三项都在首次编译前做
（TODO-HTIDE-01/02/03）；其余须在样机上验证（PI 参数、NTC 标定、
冷启动电流、休眠电流、CH224K R3=10kΩ、COMP 补偿终值）。
