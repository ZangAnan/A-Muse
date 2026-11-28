# HT-IDE3000 工程创建说明（无线直发梳固件 v1.0）

> 本目录不含现成的 `.PJT` / `.PJTX` 工程文件——HT-IDE3000 的工程文件由
> IDE 的 CodeWizard 生成，内含 IDE 版本、工具链路径等本机信息，手工伪造
> 容易出错。按下面步骤在 Windows 的 HT-IDE3000 里新建工程，约 10 分钟。

## 1. 准备

- 安装 **HT-IDE3000**（合泰官网下载，需注册；装好后自带 HT66F018 的
  设备头文件 `HT66F018.h` 与 C 编译器）。
- 把本项目 `firmware/src/` 下的全部 `.c` / `.h` 文件拷到 Windows 电脑
  （建议放在 `D:\comb-fw\` 之类无中文、无空格的路径）。
- 不需要 `regs_sim.c` 与 `comb_logic_test.c`（那两个只用于 Linux 上的 gcc 自测）。

## 2. 新建工程

1. HT-IDE3000 → File → New Project（或 Project → New）。
2. 芯片选 **HT66F018**（封装 SOP-20）。
3. 把以下文件加入工程（Add Files）：
   - `main.c`、`comb_logic.c`、`key.c`、`control.c`
   - `hal_gpio.c`、`hal_adc.c`、`hal_pwm.c`、`hal_i2c.c`、
     `hal_eeprom.c`、`hal_sleep.c`、`bq25713.c`
   - 头文件同目录即可（`#include "xxx.h"` 直接引用，不用加 Include Path）。
4. **不加** `regs_sim.c`、`comb_logic_test.c`（gcc 自测专用，见 README）。

## 3. 配置选项（Configuration Options，数据手册 p128）

在工程设置里核对以下选项（选项名以 HT-IDE 实际界面为准）：

| 选项 | 设定值 | 依据 |
|---|---|---|
| 高速振荡器 | **HIRC**（内部高速 RC） | 设计未用外部晶振 |
| HIRC 频率 | **12MHz** | 全固件时序（TM0 5ms、PWM、I2C 延时）都按 12MHz 算 |
| 低速振荡器 | **LIRC**（内部低速 RC，32kHz） | fSUB 时钟源；WDT 关机唤醒用 |
| 看门狗时钟源 | **fSUB** | 关机态 WDT 8s 唤醒依赖 fSUB |
| LVR | 保持默认（LVR 恒使能，LVRC=2.1V） | 固件不改 LVRC |
| 其他 | 保持默认 | 无特殊要求 |

## 4. 首次编译前必做的核对（TODO-HTIDE 清单）

源码里标了 TODO-HTIDE-01/02/03，三项都做完再编译（见 `src/ht66f018_regs.h`
文件头与 `src/hal_sleep.c`）：

- **TODO-HTIDE-01**：打开 HT-IDE 安装目录下的 `HT66F018.h`，逐项核对
  `src/ht66f018_regs.h` 里“HT-IDE 映射”一节的 `_xxx` 符号（寄存器名与
  位定义）是否与头文件一致；不一致的只改 `#define`，不改数值（数值以
  数据手册 Rev 2.10 为准）。
- **TODO-HTIDE-02**：核对 `hal_sleep.c` 里 `#asm` / `#endasm` 的内联汇编
  写法是否符合 HT-IDE3000 C 编译器手册（HALT / CLR WDT 两条指令）；
  若编译器不接受，改用其手册给出的等效写法（只改该文件两处函数）。
- **TODO-HTIDE-03**：确认 HT-IDE C 编译器提供 `stdint.h` / `stdbool.h`
  （预期提供）；若缺失，在 `ht66f018_regs.h` 顶部改用自定义 typedef。

## 5. 编译与烧录

1. Build → 编译，处理全部警告（目标：零警告）。
2. 生成的 `.hex` 在工程输出目录（默认与工程文件同目录的输出文件夹）。
3. `.hex` 转 `.bin` 见 `../README-firmware.md`。
4. 烧录：经 J2 ICP 口（ICPDA=LED4 网、ICPCK=LED5 网，V5 §2），用合泰
   烧录器（e-Link / ICP 工具）在 HT-IDE 里烧录；注意 ICP 脚与 LED4/LED5
   共用，量产须先烧录或用强驱动治具（设计说明 V5 §5）。

## 6. 首次上电检查清单（样机）

按 `../README-firmware.md` 的“首次上电检查”逐项做，重点是：

- BQ25713 的 ManufacturerID 读回 0x0040、配置读回校验通过
  （否则固件进 FAULT_CHG_CFG，禁加热——这是 V3 安全规则，不是 bug）；
- NTC 两点标定（EEPROM 0x00~0x04，见 `src/hal_eeprom.h`）；
- 冷启动电流实测（组 1 是否短暂超 5.5A，见评审报告）。
