/*
 * 无线直发梳固件 — 主程序 main.c v1.0
 *
 * 硬件：HT66F018（SOP-20），fSYS=fH=12MHz（HIRC），fSUB=LIRC 32kHz。
 * 需求：firmware-functional-spec-draft.md v1.0（2026-11-28 用户确认 6 点
 * 及 08:00 补充）。引脚：design-spec-v5.md §2（以 ad/connections.csv 为准）。
 *
 * 主循环：轮询式，不使用中断（EMI 恒为 0）。
 *   - TM0 每 5ms 置 T0AF 标志 → control_tick_5ms()；
 *   - 每 40 个滴答（200ms）跑一次控制步进；
 *   - 无滴答待处理时进 IDLE1（CPU 停、fSYS 继续，TM0 滴答或按键唤醒），
 *     降低运行态平均电流；
 *   - 休眠（ST_SLEEP）同样在 IDLE1 下跑（TM0 滴答继续，30 分钟关机计时不停，
 *     档位灯呼吸由 5ms 滴答推进）；
 *   - 关机（SLEEP1）：HALT，WDT 每约 8s 超时唤醒（PC 复位重跑 main，
 *     查充电）或按键唤醒（HALT 下一条指令恢复）。
 *
 * 上电/复位流程：
 *   1) 先读 STATUS 的 TO/PDF 判唤醒原因（CLR WDT 会清掉这两个标志，
 *      必须先读）；2) 初始化全部 HAL；3) BQ25713 配置 + 读回校验
 *      （两次尝试；失败则禁加热，V3 规则）；4) 未插电时立即进 SLEEP1
 *      （冷上电/WDT 唤醒后不插电不应空转耗电）。
 *
 * 本文件只在 HT-IDE3000 下编译出最终固件；Linux 上用 gcc -c 检查语法，
 * 不链接、不运行（无 HT-IDE、无真机，见 README-firmware.md）。
 */

#include <stdbool.h>
#include "comb_logic.h"
#include "control.h"
#include "hal_gpio.h"
#include "hal_adc.h"
#include "hal_pwm.h"
#include "hal_i2c.h"
#include "hal_sleep.h"
#include "bq25713.h"

int main(void)
{
    WakeCause wake;
    App app;
    bool plugged;

    /* 1) 唤醒原因：复位后第一时间读 STATUS（TO=bit5，PDF=bit4），
     *    再喂狗（CLR WDT 会清 TO/PDF）。 */
    wake = hal_get_wake_cause();
    hal_wdt_clear();

    /* 2) HAL 初始化 */
    hal_gpio_init();
    hal_adc_init();
    hal_pwm_init();
    hal_i2c_init();
    hal_wdt_init_8s();   /* WDT 使能，约 8s 超时（关机态唤醒用；运行态每 200ms 喂狗） */
    control_init(&app);

    /* 3) BQ25713：配置 + 读回校验（V3 安全规则）。失败重试一次；
     *    仍失败则 chg_ok=false——开机尝试会进 FAULT_CHG_CFG，禁加热。 */
    app.chg_ok = bq_init();
    if (!app.chg_ok) {
        app.chg_ok = bq_init();
    }

    /* 4) 未插电时不空转：立即进 SLEEP1（WDT 8s 唤醒查充电 / 按键唤醒）。
     *    冷上电与 WDT 超时唤醒都走这里；按键唤醒不会重跑 main，
     *    而是在 HALT 下一条指令恢复（见下面主循环）。 */
    plugged = bq_is_plugged();
    app.plugged_in = plugged;
    if (!plugged && (wake == WAKE_COLD || wake == WAKE_WDT_TIMEOUT ||
                     wake == WAKE_WDT_RESET)) {
        hal_enter_sleep1();
        /* 按键唤醒时从这里恢复；WDT 超时唤醒时 PC 复位重跑 main，不会到这里。 */
    }
    if (!app.chg_ok) {
        /* 充电配置不可信：上电即故障态（禁加热，V3 规则），等用户长按关机 */
        control_enter_fault(&app, FAULT_CHG_CFG);
    }

    /* 5) 主循环：5ms 滴答驱动全部逻辑；无滴答待处理时进 IDLE1
     *    （CPU 停、fSYS 继续，TM0 滴答或按键唤醒，最多晚一个滴答 5ms，
     *    对 5ms 时基无影响），大幅降低运行态平均电流。 */
    for (;;) {
        if (hal_tick_ready()) {
            control_tick_5ms(&app);
        } else {
            hal_enter_idle1();
            /* TM0 滴答（T0AF）或按键（PAWU）唤醒后从这里恢复，继续循环 */
        }
        /* 关机态、未插电、空闲 ≥5s → 进 SLEEP1 省电（WDT 8s 唤醒查充电） */
        if (control_should_sleep(&app)) {
            hal_enter_sleep1();
            /* 按键唤醒时从这里恢复，继续循环（按键扫描会看到本次按下）；
             * WDT 超时唤醒时 PC 复位重跑 main。 */
        }
    }
}
