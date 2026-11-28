/*
 * 无线直发梳固件 — 低功耗 HAL hal_sleep.h v1.0
 *
 * 依据：HT66F018 数据手册 Rev 2.10（振荡器/电源管理节、看门狗节、中断节）。
 *
 * 本固件不使用中断，全部轮询；EMI 恒为 0。HALT 唤醒时（中断标志由低变高
 * 即唤醒，与使能位无关），无中断服务程序可跳，执行在 HALT 下一条指令恢复。
 *
 * 两种低功耗态（需求 §2.7）：
 *  - 休眠（IDLE1）：HALT + IDLEN=1 + FSYSON=1。CPU 停，fSYS 继续，
 *    TM0 滴答继续走（30 分钟关机计时不停），按键（PAWU）唤醒。
 *    实测电流量级：fSYS=12MHz 运行时约 1.5~2.5mA（手册电气特性），
 *    IDLE1 下 CPU 停转、振荡器与 TM 运行，20 分钟约耗 0.3~0.8mAh，
 *    相对 37Wh 电池包可忽略，故休眠用 IDLE1 而不用反复 WDT 唤醒。
 *  - 关机（SLEEP1）：HALT + IDLEN=0 + LVDEN=1（或 WDT 使能且时钟源为 fSUB）。
 *    CPU 停，fSUB（LIRC 32kHz）继续，WDT 每约 8s 超时唤醒一次
 *    （WDT 超时唤醒时仅 PC/SP 复位，程序从复位向量重跑，见 hal_get_wake_cause）。
 *    关机态电流目标 <50µA（不含保护板自耗）。
 *
 * 唤醒原因（STATUS 寄存器：TO=bit5，PDF=bit4；复位后第一时间读出并保存，
 * 因为 CLR WDT 会清掉这两个标志）：
 *   冷上电：TO=0，PDF=0；WDT 超时唤醒：TO=1，PDF=1；
 *   按键/中断唤醒：TO=0，PDF=1；正常运行中 WDT 复位：TO=1，PDF=0。
 *
 * WDT（WDTC 寄存器）：WE4~0=7~3（10101=禁，01010=使能，其他值=复位 MCU），
 * WS2~0=2~0（000=2^8/fS … 111=2^18/fS；fSUB=32kHz 时 2^18≈8.0s）。
 * 关机态 WDT=8s 周期唤醒查充电；正常运行态主循环每步喂狗（CLR WDT）。
 */

#ifndef HAL_SLEEP_H
#define HAL_SLEEP_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WAKE_COLD = 0,      /* 冷上电（TO=0，PDF=0） */
    WAKE_WDT_TIMEOUT,   /* SLEEP/IDLE 中 WDT 超时唤醒（TO=1，PDF=1） */
    WAKE_PIN,           /* 按键/其他中断标志唤醒（TO=0，PDF=1） */
    WAKE_WDT_RESET      /* 正常运行中 WDT 超时复位（TO=1，PDF=0）：属异常复位 */
} WakeCause;

void hal_wdt_clear(void);              /* CLR WDT：喂狗 */
void hal_wdt_init_8s(void);            /* WDTC：使能，WS=111（≈8s，fSUB=32kHz） */
void hal_wdt_disable(void);            /* WDTC：WE=10101，禁用 */
WakeCause hal_get_wake_cause(void);    /* 读 STATUS 的 TO/PDF（复位后第一时间调用） */
void hal_enter_idle1(void);            /* 休眠：IDLEN=1 + FSYSON=1 + HALT */
void hal_enter_sleep1(void);           /* 关机：IDLEN=0 + HALT（WDT 8s 唤醒查充电） */

#ifdef __cplusplus
}
#endif

#endif /* HAL_SLEEP_H */
