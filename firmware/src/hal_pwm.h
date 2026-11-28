/*
 * 无线直发梳固件 — TM/PWM HAL hal_pwm.h v1.0
 *
 * 寄存器/位定义依据：HT66F018 数据手册 Rev 2.10（TM 节）。
 * TM0=STM（16 位，TP0 不用），TM1=PTM（10 位，TP1/PA7），TM2=CTM（16 位，TP2/PB3）。
 * TMnC0：TnPAU=7，TnCK2~0=6~4，TnON=3；TMnC1：TnM1~0=7~6，TnIO1~0=5~4，
 * TnOC=3，TnPOL=2，TnDPX/TnCAPTS=1，TnCCLR=0；TMPC：T2CP=2，T1CP=1，T0CP=0。
 *
 * 时基（TM0，STM 定时/计数模式，比较器 A 匹配清零）：
 *   时钟 fSYS/4 = 3MHz，CCRA=15000 → 5.000ms 精确滴答（3MHz×5ms=15000）。
 *   主循环轮询 T0AF 标志（MFI0 bit5），置位即一个滴答，程序写 0 清除
 *   （手册中断节：TM 标志无自动复位，须由程序清除，如 `clr ADF` 之例）。
 *   40 个滴答 = 200ms 控制步进。
 *
 * 加热 PWM（两路硬件 PWM，V5 §1）：
 *   组 1 TM1（PTM）：时钟 fH/64=187.5kHz，CCRP=187 → 1002.7Hz；
 *     占空比 CCRA = duty‰ × 187 / 1000（0~187；CCRA≥CCRP 即 100%）。
 *   组 2 TM2（CTM）：时钟 fSYS/4=3MHz，CCRP=12 → 周期 256×12=3072 时钟，
 *     976.6Hz；占空比 CCRA = duty‰ × 3072 / 1000（0~3072）。
 *   两路均为 TnM1~0=10（PWM），TnIO1~0=10（PWM 输出），TnOC=1（高有效），
 *   TnDPX=0（CTM：CCRP=周期，CCRA=占空比）。
 *   CCRA/CCRP 写顺序：先低字节（进缓冲），后高字节（锁存）——手册 TM 节。
 *   关断安全：TnON=0 后同时清 TMPC 对应位、GPIO 拉低（栅极另有 10kΩ 下拉，
 *   V5 §6，双保险），避免 TM 停转后 TP 脚电平不定。
 */

#ifndef HAL_PWM_H
#define HAL_PWM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TICK_5MS_PER_CONTROL_STEP 40  /* 40×5ms = 200ms 控制步进 */

void hal_pwm_init(void);               /* TM0 滴答 + TM1/TM2 PWM 配置（暂不起振） */
bool hal_tick_ready(void);             /* TM0 的 5ms 滴答到否（到则清 T0AF 并返回 true） */
void hal_pwm_heat1_set(int duty_permille); /* 组 1 占空比 0..1000‰（0=关断输出） */
void hal_pwm_heat2_set(int duty_permille); /* 组 2 占空比 0..1000‰ */
void hal_pwm_heat_off(void);           /* 两组全关：停 TM + TMPC 切回 GPIO + 拉低 */

#ifdef __cplusplus
}
#endif

#endif /* HAL_PWM_H */
