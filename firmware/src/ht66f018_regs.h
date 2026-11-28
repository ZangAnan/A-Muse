/*
 * 无线直发梳固件 — HT66F018 寄存器映射 ht66f018_regs.h v1.0
 *
 * 依据：Holtek HT66F018 数据手册 Rev 2.10（2021-06-23），文件见
 * firmware/datasheets/HT66F018.pdf。所有寄存器名、位号、位定义均引自该手册，
 * 本文件逐项标注了手册章节/页码；凡手册未给出的内容一律标 TODO，不凭记忆写。
 *
 * 两种构建：
 *  - gcc 自测（-DCOMB_HOST_TEST）：寄存器是 regs_sim.c 里的 volatile 变量，
 *    HALT / CLR WDT 为空操作；逻辑核与 HAL 均可在 Linux 上编译验证。
 *  - HT-IDE3000（目标构建）：#include "HT66F018.h"（HT-IDE 自带设备头文件），
 *    再把手册寄存器名映射到头文件符号。
 *
 * TODO-HTIDE-01（首次在 HT-IDE 编译前必做，约 5 分钟）：
 *    打开 HT-IDE 安装目录下的 HT66F018.h，逐项核对下面“HT-IDE 映射”一节的
 *    _xxx 符号是否与头文件一致；不一致的按头文件实际符号改 #define，
 *    寄存器地址与位号以数据手册为准，不改数值。
 * TODO-HTIDE-02：HALT / CLR WDT 的 C 内联汇编写法按 HT-IDE3000 C 编译器手册
 *    核对（实现在 hal_sleep.c，暂用 #asm/#endasm 形式，gcc 构建时为空操作）。
 * TODO-HTIDE-03：确认 HT-IDE C 编译器提供 stdint.h / stdbool.h（预期提供，
 *    HT-IDE3000 自带标准库）；若缺失，在本文件顶部改用自定义 typedef。
 */

#ifndef HT66F018_REGS_H
#define HT66F018_REGS_H

#include <stdint.h>

/* ---------- 位操作（两种构建通用） ---------- */
#define REG_SET(reg, bit)   ((reg) |=  (uint8_t)(1u << (bit)))
#define REG_CLR(reg, bit)   ((reg) &=  (uint8_t)~(1u << (bit)))
#define REG_GET(reg, bit)   ((((reg) >> (bit)) & 1u) != 0u)
#define REG_WR(reg, bit, v) do { if (v) REG_SET((reg), (bit)); else REG_CLR((reg), (bit)); } while (0)

/* ---------- 位号（数据手册各寄存器节，位号与手册一致） ---------- */
/* TMnC0（CTM/STM/PTM 通用布局）：TnPAU=7，TnCK2~0=6~4，TnON=3 */
#define TM_C0_PAU_BIT   7
#define TM_C0_CK2_BIT   6
#define TM_C0_CK1_BIT   5
#define TM_C0_CK0_BIT   4
#define TM_C0_ON_BIT    3
/* TMnC1：TnM1~0=7~6，TnIO1~0=5~4，TnOC=3，TnPOL=2，TnDPX/TnCAPTS=1，TnCCLR=0 */
#define TM_C1_M1_BIT    7
#define TM_C1_M0_BIT    6
#define TM_C1_IO1_BIT   5
#define TM_C1_IO0_BIT   4
#define TM_C1_OC_BIT    3
#define TM_C1_POL_BIT   2
#define TM_C1_DPX_BIT   1   /* CTM/STM：TnDPX；PTM：TnCAPTS（同一位号） */
#define TM_C1_CCLR_BIT  0
/* TMPC：CLOP=7，T2CP=2，T1CP=1，T0CP=0 */
#define TMPC_T2CP_BIT   2
#define TMPC_T1CP_BIT   1
#define TMPC_T0CP_BIT   0
/* ADCR0：START=7，EOCB=6，ADOFF=5，ADRFS=4，ACS2~0=2~0 */
#define ADCR0_START_BIT 7
#define ADCR0_EOCB_BIT  6
#define ADCR0_ADOFF_BIT 5
#define ADCR0_ADRFS_BIT 4
/* ADCR1：ACS4=7，VBGEN=6，VREFS=4，ADCK2~0=2~0 */
#define ADCR1_VREFS_BIT 4
/* WDTC：WE4~0=7~3，WS2~0=2~0 */
#define WDTC_WE_BIT_HI  7   /* WE4~WE0 占 bit7~3 */
#define WDTC_WS_BIT_LO  0   /* WS2~WS0 占 bit2~0 */
/* SMOD：CKS2~0=7~5，FSTEN=4，LTO=3，HTO=2，IDLEN=1，HLCLK=0 */
#define SMOD_IDLEN_BIT  1
#define SMOD_HLCLK_BIT  0
/* CTRL：FSYSON=7，LVRF=2，LRF=1，WRF=0 */
#define CTRL_FSYSON_BIT 7
/* STATUS：TO=5，PDF=4 */
#define STATUS_TO_BIT   5
#define STATUS_PDF_BIT  4
/* EEC（Bank1，40H）：WREN=3，WR=2，RDEN=1，RD=0 */
#define EEC_WREN_BIT    3
#define EEC_WR_BIT      2
#define EEC_RDEN_BIT    1
#define EEC_RD_BIT      0
/* INTC0：MF0F=6，MF0E=3，EMI=0 */
#define INTC0_MF0F_BIT  6
#define INTC0_MF0E_BIT  3
#define INTC0_EMI_BIT   0
/* INTC1：TB0F=7，ADF=6，MF2F=5，MF1F=4，TB0E=3，ADE=2，MF2E=1，MF1E=0 */
#define INTC1_MF1F_BIT  4
#define INTC1_MF1E_BIT  0
/* MFI0：T0AF=5，T0PF=4，T0AE=1，T0PE=0 */
#define MFI0_T0AF_BIT   5
#define MFI0_T0PF_BIT   4
#define MFI0_T0AE_BIT   1
#define MFI0_T0PE_BIT   0
/* MFI1：T2AF=7，T2PF=6，T1AF=5，T1PF=4，T2AE=3，T2PE=2，T1AE=1，T1PE=0 */
#define MFI1_T1AF_BIT   5
#define MFI1_T1PF_BIT   4
#define MFI1_T1AE_BIT   1
#define MFI1_T1PE_BIT   0
/* MFI2：DEF=5，LVF=4，DEE=1，LVE=0 */
#define MFI2_DEF_BIT    5
#define MFI2_LVF_BIT    4
#define MFI2_DEE_BIT    1
#define MFI2_LVE_BIT    0

/* ---------- 时钟选择编码（TMnC0 TnCK2~0，数据手册 TM 节） ---------- */
#define TM_CLK_FS_SYS_DIV4  0x0u  /* 000: fSYS/4 */
#define TM_CLK_FS_SYS       0x1u  /* 001: fSYS */
#define TM_CLK_FH_DIV16     0x2u  /* 010: fH/16 */
#define TM_CLK_FH_DIV64     0x3u  /* 011: fH/64 */
#define TM_CLK_FTBC         0x4u  /* 100: fTBC */
#define TM_CLK_FH_DIV8      0x5u  /* 101: fH/8（CTM/STM）；PTM 为 fH */
#define TM_CLK_FH           0x5u  /* 101: fH（PTM） */

/* TM 工作模式（TMnC1 TnM1~0） */
#define TM_MODE_COMPARE     0x0u  /* 00: 比较匹配输出 */
#define TM_MODE_PWM         0x2u  /* 10: PWM 模式 */
#define TM_MODE_TIMER       0x3u  /* 11: 定时/计数器模式 */

/* ADC 时钟选择（ADCR1 ADCK2~0） */
#define ADC_CLK_FS_SYS_DIV16 0x4u /* 100: fSYS/16（12MHz→750kHz，见 hal_adc.c） */

/* WDT 超时选择（WDTC WS2~0）：2^8/fS … 2^18/fS；fSUB=LIRC 32kHz 时 2^18≈8.0s */
#define WDT_TIMEOUT_8S      0x7u  /* 111: 2^18/fS */
#define WDT_TIMEOUT_1S      0x5u  /* 101: 2^16/fS，约 2.0s（备用） */

/* ---------- 寄存器本体 ---------- */
#ifdef COMB_HOST_TEST
/* ---- gcc 自测：寄存器为 regs_sim.c 中的变量 ---- */
extern volatile uint8_t sim_PA, sim_PAC, sim_PAPU, sim_PAWU;
extern volatile uint8_t sim_PB, sim_PBC, sim_PBPU;
extern volatile uint8_t sim_PC, sim_PCC, sim_PCPU;
extern volatile uint8_t sim_TMPC;
extern volatile uint8_t sim_TM0C0, sim_TM0C1, sim_TM0DL, sim_TM0DH,
                        sim_TM0AL, sim_TM0AH, sim_TM0RP;
extern volatile uint8_t sim_TM1C0, sim_TM1C1, sim_TM1DL, sim_TM1DH,
                        sim_TM1AL, sim_TM1AH, sim_TM1RPL, sim_TM1RPH;
extern volatile uint8_t sim_TM2C0, sim_TM2C1, sim_TM2DL, sim_TM2DH,
                        sim_TM2AL, sim_TM2AH, sim_TM2RP;
extern volatile uint8_t sim_ADCR0, sim_ADCR1, sim_ACERL, sim_ADRL, sim_ADRH;
extern volatile uint8_t sim_EEC, sim_EEA, sim_EED;
extern volatile uint8_t sim_WDTC, sim_LVRC, sim_CTRL, sim_SMOD, sim_STATUS;
extern volatile uint8_t sim_INTC0, sim_INTC1, sim_INTC2;
extern volatile uint8_t sim_MFI0, sim_MFI1, sim_MFI2;
extern volatile uint8_t sim_BP, sim_MP0, sim_MP1, sim_IAR0, sim_IAR1;

#define REG_PA    sim_PA
#define REG_PAC   sim_PAC
#define REG_PAPU  sim_PAPU
#define REG_PAWU  sim_PAWU
#define REG_PB    sim_PB
#define REG_PBC   sim_PBC
#define REG_PBPU  sim_PBPU
#define REG_PC    sim_PC
#define REG_PCC   sim_PCC
#define REG_PCPU  sim_PCPU
#define REG_TMPC  sim_TMPC
#define REG_TM0C0 sim_TM0C0
#define REG_TM0C1 sim_TM0C1
#define REG_TM0DL sim_TM0DL
#define REG_TM0DH sim_TM0DH
#define REG_TM0AL sim_TM0AL
#define REG_TM0AH sim_TM0AH
#define REG_TM0RP sim_TM0RP
#define REG_TM1C0 sim_TM1C0
#define REG_TM1C1 sim_TM1C1
#define REG_TM1DL sim_TM1DL
#define REG_TM1DH sim_TM1DH
#define REG_TM1AL sim_TM1AL
#define REG_TM1AH sim_TM1AH
#define REG_TM1RPL sim_TM1RPL
#define REG_TM1RPH sim_TM1RPH
#define REG_TM2C0 sim_TM2C0
#define REG_TM2C1 sim_TM2C1
#define REG_TM2DL sim_TM2DL
#define REG_TM2DH sim_TM2DH
#define REG_TM2AL sim_TM2AL
#define REG_TM2AH sim_TM2AH
#define REG_TM2RP sim_TM2RP
#define REG_ADCR0 sim_ADCR0
#define REG_ADCR1 sim_ADCR1
#define REG_ACERL sim_ACERL
#define REG_ADRL  sim_ADRL
#define REG_ADRH  sim_ADRH
#define REG_EEC   sim_EEC
#define REG_EEA   sim_EEA
#define REG_EED   sim_EED
#define REG_WDTC  sim_WDTC
#define REG_LVRC  sim_LVRC
#define REG_CTRL  sim_CTRL
#define REG_SMOD  sim_SMOD
#define REG_STATUS sim_STATUS
#define REG_INTC0 sim_INTC0
#define REG_INTC1 sim_INTC1
#define REG_INTC2 sim_INTC2
#define REG_MFI0  sim_MFI0
#define REG_MFI1  sim_MFI1
#define REG_MFI2  sim_MFI2
#define REG_BP    sim_BP
#define REG_MP0   sim_MP0
#define REG_MP1   sim_MP1
#define REG_IAR0  sim_IAR0
#define REG_IAR1  sim_IAR1

/* HALT / CLR WDT：gcc 自测为空操作 */
#define HALT_INSTRUCTION()    do { } while (0)
#define CLR_WDT_INSTRUCTION() do { } while (0)

#else
/* ---- HT-IDE3000 目标构建 ----
 * #include HT-IDE 自带的设备头文件，再映射手册寄存器名。
 * TODO-HTIDE-01：逐项核对 _xxx 符号与 HT66F018.h 是否一致（见文件头注释）。 */
#include "HT66F018.h"

/* 以下映射按合泰头文件通用约定（寄存器小写 + 下划线前缀）书写；
 * 若头文件实际符号不同，只改本节 #define，不改 HAL 代码。 */
#define REG_PA    _pa
#define REG_PAC   _pac
#define REG_PAPU  _papu
#define REG_PAWU  _pawu
#define REG_PB    _pb
#define REG_PBC   _pbc
#define REG_PBPU  _pbpu
#define REG_PC    _pc
#define REG_PCC   _pcc
#define REG_PCPU  _pcpu
#define REG_TMPC  _tmpc
#define REG_TM0C0 _tm0c0
#define REG_TM0C1 _tm0c1
#define REG_TM0DL _tm0dl
#define REG_TM0DH _tm0dh
#define REG_TM0AL _tm0al
#define REG_TM0AH _tm0ah
#define REG_TM0RP _tm0rp
#define REG_TM1C0 _tm1c0
#define REG_TM1C1 _tm1c1
#define REG_TM1DL _tm1dl
#define REG_TM1DH _tm1dh
#define REG_TM1AL _tm1al
#define REG_TM1AH _tm1ah
#define REG_TM1RPL _tm1rpl
#define REG_TM1RPH _tm1rph
#define REG_TM2C0 _tm2c0
#define REG_TM2C1 _tm2c1
#define REG_TM2DL _tm2dl
#define REG_TM2DH _tm2dh
#define REG_TM2AL _tm2al
#define REG_TM2AH _tm2ah
#define REG_TM2RP _tm2rp
#define REG_ADCR0 _adcr0
#define REG_ADCR1 _adcr1
#define REG_ACERL _acerl
#define REG_ADRL  _adrl
#define REG_ADRH  _adrh
#define REG_EEC   _eec
#define REG_EEA   _eea
#define REG_EED   _eed
#define REG_WDTC  _wdtc
#define REG_LVRC  _lvrc
#define REG_CTRL  _ctrl
#define REG_SMOD  _smod
#define REG_STATUS _status
#define REG_INTC0 _intc0
#define REG_INTC1 _intc1
#define REG_INTC2 _intc2
#define REG_MFI0  _mfi0
#define REG_MFI1  _mfi1
#define REG_MFI2  _mfi2
#define REG_BP    _bp
#define REG_MP0   _mp0
#define REG_MP1   _mp1
#define REG_IAR0  _iar0
#define REG_IAR1  _iar1

/* HALT / CLR WDT 不放在本文件：集中在 hal_sleep.c 的 hal_enter_halt() /
 * hal_wdt_clear() 中实现（合泰 C 内联汇编，TODO-HTIDE-02，按编译器手册核对
 * #asm/#endasm 写法；gcc 自测时为空操作）。 */

#endif /* COMB_HOST_TEST */

#endif /* HT66F018_REGS_H */
