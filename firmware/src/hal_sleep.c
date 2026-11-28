/*
 * 无线直发梳固件 — 低功耗 HAL hal_sleep.c v1.0
 *
 * SMOD 寄存器：IDLEN=bit1（1=HALT 进 IDLE，0=HALT 进 SLEEP），HLCLK=bit0
 * （1=fSYS=fH）。POR=0x03（IDLEN=1，HLCLK=1），即默认 fSYS=12MHz。
 * CTRL 寄存器：FSYSON=bit7（IDLE 时 fSYS 是否继续）。
 * SLEEP1 要求 LVDEN=1 或 WDT 使能且时钟源为 fSUB：本机 WDT 使能、时钟源
 * fSUB（LIRC），满足条件（LVDEN 由 LVDC/LVD 配置，本机不另行开关 LVD，
 * LVR 恒使能、LVRC 保持 POR 值 0x55=2.1V，见 main.c）。
 *
 * 进入 HALT 前防误唤醒（手册中断节）：
 *   不需要的唤醒源先把对应标志置 1（标志由低变高才唤醒）。
 *   休眠（IDLE1）：TM0 滴答本身每 5ms 置 T0AF，是有意的唤醒源，不处理；
 *   关机（SLEEP1）：TM0 已停（fSYS 停），只留 WDT 与 PAWU；把 LVD 标志
 *   LVF（MFI2 bit4）置 1，防止 LVD 误唤醒。
 */

#include "hal_sleep.h"
#include "ht66f018_regs.h"

#ifdef COMB_HOST_TEST
/* gcc 自测：HALT / CLR WDT 为空操作 */
static void asm_halt(void) { }
static void asm_clr_wdt(void) { }
#else
/* 目标构建：合泰 C 内联汇编。
 * TODO-HTIDE-02：按 HT-IDE3000 C 编译器手册核对 #asm/#endasm 写法；
 * 若编译器不接受，改用其手册给出的等效写法（只改本处两函数）。 */
static void asm_halt(void)
{
#asm
    HALT
#endasm
}

static void asm_clr_wdt(void)
{
#asm
    CLR WDT
#endasm
}
#endif

void hal_wdt_clear(void)
{
    asm_clr_wdt();
}

void hal_wdt_init_8s(void)
{
    /* WDTC：WE4~0=01010（使能），WS2~0=111（2^18/fSUB，约 8s）→ 0x57 */
    REG_WDTC = 0x57;
}

void hal_wdt_disable(void)
{
    /* WDTC：WE4~0=10101（禁用），WS 保持 111 → 0xAF */
    REG_WDTC = 0xAF;
}

WakeCause hal_get_wake_cause(void)
{
    bool to = REG_GET(REG_STATUS, STATUS_TO_BIT);
    bool pdf = REG_GET(REG_STATUS, STATUS_PDF_BIT);
    if (to && pdf) return WAKE_WDT_TIMEOUT;
    if (!to && pdf) return WAKE_PIN;
    if (to && !pdf) return WAKE_WDT_RESET;
    return WAKE_COLD;
}

void hal_enter_idle1(void)
{
    /* IDLEN=1（HALT 进 IDLE），FSYSON=1（IDLE 时 fSYS 继续，TM0 滴答不停） */
    REG_SET(REG_SMOD, SMOD_IDLEN_BIT);
    REG_SET(REG_CTRL, CTRL_FSYSON_BIT);
    asm_halt();   /* 执行后 CPU 停；T0AF 每 5ms 或 PA1 按键唤醒，恢复执行 */
}

void hal_enter_sleep1(void)
{
    /* 防 LVD 误唤醒：先把 LVF 标志置 1（MFI2 bit4） */
    REG_SET(REG_MFI2, MFI2_LVF_BIT);
    /* IDLEN=0（HALT 进 SLEEP）；WDT 已使能且时钟源 fSUB，fSUB 继续走 */
    REG_CLR(REG_SMOD, SMOD_IDLEN_BIT);
    asm_halt();   /* 执行后 CPU 停；WDT 超时（PC 复位重跑）或 PA1 按键唤醒 */
}
