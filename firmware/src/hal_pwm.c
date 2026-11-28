/*
 * 无线直发梳固件 — TM/PWM HAL hal_pwm.c v1.0
 *
 * 数值验算（fSYS=fH=12MHz）：
 *   TM0 滴答：fSYS/4=3MHz，CCRA=15000 → 3,000,000/15,000=200Hz，即 5.000ms。
 *   TM1 组 1：fH/64=187,500Hz，CCRP=187 → 187,500/187=1002.7Hz；
 *     CCRA=duty‰×187/1000，满占空比 187（CCRA≥CCRP 即 100%，手册 PTM 节）。
 *   TM2 组 2：fSYS/4=3MHz，CCRP=12 → 周期 256×12=3072 时钟，
 *     3,000,000/3072=976.6Hz；CCRA=duty‰×3072/1000，满占空比 3072。
 */

#include "hal_pwm.h"
#include "ht66f018_regs.h"

/* TM0（STM）控制字：TnCK=000（fSYS/4），TnON=1 → 0x08；
 * TM0C1：TnM1~0=11（定时/计数），TnCCLR=1（比较器 A 匹配清零）→ 0xC1。 */
#define TM0_C0_VALUE 0x08u
#define TM0_C1_VALUE 0xC1u
#define TM0_CCRA_VALUE 15000u   /* 0x3A98 */

/* TM1（PTM）控制字：TnCK=011（fH/64），TnON=1 → 0x38；
 * TM1C1：TnM1~0=10（PWM），TnIO1~0=10（PWM 输出），TnOC=1（高有效）→ 0xA8。 */
#define TM1_C0_VALUE 0x38u
#define TM1_C1_VALUE 0xA8u
#define TM1_CCRP_VALUE 187u     /* 周期（10 位） */
/* TM2（CTM）控制字：TnCK=000（fSYS/4），TnON=1 → 0x08；
 * TM2C1：与 TM1 相同（TnDPX=0：CCRP=周期，CCRA=占空比）→ 0xA8。 */
#define TM2_C0_VALUE 0x08u
#define TM2_C1_VALUE 0xA8u
#define TM2_CCRP_VALUE 12u      /* 周期 = 256×12 = 3072 时钟 */
#define TM2_PERIOD_CLOCKS 3072u

void hal_pwm_init(void)
{
    /* ---- TM0 5ms 滴答（STM，定时/计数模式，比较器 A 匹配清零） ---- */
    REG_TM0C0 = 0x00;            /* 先停表再改模式（手册要求） */
    REG_TM0C1 = TM0_C1_VALUE;
    REG_TM0RP = 0x00;            /* CCRP 不用（TnCCLR=1 时由比较器 A 清零） */
    REG_TM0AL = (uint8_t)(TM0_CCRA_VALUE & 0xFFu);        /* 先低字节（进缓冲） */
    REG_TM0AH = (uint8_t)((TM0_CCRA_VALUE >> 8) & 0xFFu); /* 后高字节（锁存） */
    REG_CLR(REG_MFI0, MFI0_T0AF_BIT);  /* 清比较器 A 标志 */
    REG_TM0C0 = TM0_C0_VALUE;    /* TnON=1：起振，计数器清零 */

    /* ---- TM1 组 1 PWM（PTM，暂不起振；起振由 hal_pwm_heat1_set 控制） ---- */
    REG_TM1C0 = 0x00;
    REG_TM1C1 = TM1_C1_VALUE;
    REG_TM1RPL = (uint8_t)(TM1_CCRP_VALUE & 0xFFu);
    REG_TM1RPH = (uint8_t)((TM1_CCRP_VALUE >> 8) & 0x03u);
    REG_TM1AL = 0x00;
    REG_TM1AH = 0x00;

    /* ---- TM2 组 2 PWM（CTM，暂不起振） ---- */
    REG_TM2C0 = 0x00;
    REG_TM2C1 = TM2_C1_VALUE;
    REG_TM2RP = TM2_CCRP_VALUE;
    REG_TM2AL = 0x00;
    REG_TM2AH = 0x00;

    /* TP 脚暂不交给 TM（TMPC=0），由 GPIO 拉低；起振时再置位 */
    REG_CLR(REG_TMPC, TMPC_T1CP_BIT);
    REG_CLR(REG_TMPC, TMPC_T2CP_BIT);
    REG_CLR(REG_PA, 7);   /* PA7/TP1 拉低 */
    REG_CLR(REG_PB, 3);   /* PB3/TP2 拉低 */
}

bool hal_tick_ready(void)
{
    if (REG_GET(REG_MFI0, MFI0_T0AF_BIT)) {
        REG_CLR(REG_MFI0, MFI0_T0AF_BIT);  /* 程序写 0 清除（手册中断节） */
        return true;
    }
    return false;
}

void hal_pwm_heat1_set(int duty_permille)
{
    uint16_t ccra;
    if (duty_permille <= 0) {
        /* 0 占空比：停表 + 脚切回 GPIO 拉低（与 hal_pwm_heat_off() 同策略） */
        REG_TM1C0 = 0x00;
        REG_CLR(REG_TMPC, TMPC_T1CP_BIT);
        REG_CLR(REG_PA, 7);
        return;
    }
    if (duty_permille > 1000) duty_permille = 1000;
    ccra = (uint16_t)((long)duty_permille * (long)TM1_CCRP_VALUE / 1000L);
    if (ccra == 0) ccra = 1;    /* 需求 >0 时至少给 1 个时钟，避免“要加热却无输出” */
    if (ccra > TM1_CCRP_VALUE) ccra = TM1_CCRP_VALUE;
    REG_TM1AL = (uint8_t)(ccra & 0xFFu);         /* 先低字节 */
    REG_TM1AH = (uint8_t)((ccra >> 8) & 0x03u);  /* 后高字节（10 位） */
    if (!REG_GET(REG_TM1C0, TM_C0_ON_BIT)) {
        /* 仅在停表时起振：TnON 0→1 会清零计数器，已在运行时不重复写，
         * 避免占空比更新时打断当前 PWM 周期。 */
        REG_SET(REG_TMPC, TMPC_T1CP_BIT);        /* PA7 交给 TM1 */
        REG_TM1C0 = TM1_C0_VALUE;                /* TnON=1：起振 */
    }
}

void hal_pwm_heat2_set(int duty_permille)
{
    uint32_t ccra;
    if (duty_permille <= 0) {
        REG_TM2C0 = 0x00;
        REG_CLR(REG_TMPC, TMPC_T2CP_BIT);
        REG_CLR(REG_PB, 3);
        return;
    }
    if (duty_permille > 1000) duty_permille = 1000;
    ccra = (uint32_t)duty_permille * TM2_PERIOD_CLOCKS / 1000u;
    if (ccra == 0) ccra = 1;
    if (ccra > TM2_PERIOD_CLOCKS) ccra = TM2_PERIOD_CLOCKS;
    REG_TM2AL = (uint8_t)(ccra & 0xFFu);         /* 先低字节 */
    REG_TM2AH = (uint8_t)((ccra >> 8) & 0xFFu);  /* 后高字节（16 位） */
    if (!REG_GET(REG_TM2C0, TM_C0_ON_BIT)) {
        /* 仅在停表时起振（同组 1，避免占空比更新打断当前周期）。 */
        REG_SET(REG_TMPC, TMPC_T2CP_BIT);        /* PB3 交给 TM2 */
        REG_TM2C0 = TM2_C0_VALUE;                /* TnON=1：起振 */
    }
}

void hal_pwm_heat_off(void)
{
    REG_TM1C0 = 0x00;
    REG_TM2C0 = 0x00;
    REG_CLR(REG_TMPC, TMPC_T1CP_BIT);
    REG_CLR(REG_TMPC, TMPC_T2CP_BIT);
    REG_CLR(REG_PA, 7);
    REG_CLR(REG_PB, 3);
}
