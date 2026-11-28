/*
 * 无线直发梳固件 — 应用控制层 control.h v1.0
 *
 * 把 comb_logic（可移植逻辑核）与 HAL 接起来，跑整机状态机：
 *   ST_OFF →（长按 1.5s）→ ST_HEATING ⇄ ST_REGULATING
 *   ST_HEATING/ST_REGULATING →（10 分钟无操作）→ ST_SLEEP
 *     （档位灯全呼吸、电量灯熄、PWM 全关、ION 关；任意短按唤醒恢复原档位）
 *   ST_SLEEP →（30 分钟无操作，自最后一次按键起算）→ ST_OFF
 *   任意态 →（故障锁存）→ ST_FAULT →（长按）→ ST_OFF
 *   ST_OFF + 插电 → 充电显示（常亮格数 + 下一格闪烁）；拔电 5s 后进 SLEEP1。
 *
 * 时序：主循环每 5ms 滴答调 control_tick_5ms()；每 40 个滴答（200ms）
 * 调 control_step_200ms()。全部状态转移集中在本层，HAL 只做单步操作。
 */

#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "comb_logic.h"
#include "key.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 关机态（ST_OFF）且未插电时，进 SLEEP1 前的等待时间：5s */
#define OFF_TO_SLEEP_TICKS 1000u

typedef struct {
    Comb comb;
    IdleTimer idle;
    Key key;
    Fault fault;             /* 锁存的故障原因（FAULT_NONE=无） */
    int cal_160, cal_200;    /* NTC 两点标定（EEPROM，无有效值时用默认值） */
    bool chg_ok;             /* BQ25713 配置校验通过（false 时禁加热，V3 规则） */
    bool plugged_in;         /* 经 I2C 回读 AC_STAT */
    bool low_batt;           /* vbat <= 6.6V（暂定，≤20%） */
    int vbat_mv;
    int temp_c;
    int i1_x10, i2_x10;      /* 两组电流，0.1A */
    uint16_t bq_status;      /* 最近一次 ChargerStatus 读值 */
    uint32_t sleep_ticks;     /* 进入休眠后的 5ms tick 数（呼吸灯相位） */
    uint32_t tick_count;     /* 上电后的 5ms tick 总数（闪烁相位） */
    uint32_t off_ticks;       /* 进入关机态（或关机态内最后一次按键）后的 tick 数 */
    uint8_t control_div;     /* 0..39：满 40 调一次 control_step_200ms() */
    uint8_t chg_poll_div;    /* 控制步进计数：每 25 步（5s）轮询一次充电器 */
    uint16_t wdt_div;        /* 控制步进计数：每 300 步（60s）续一次 BQ 看门狗 */
    uint8_t oc_confirm;      /* 单组超限连续确认计数（2 步 = 400ms 才锁存） */
    uint8_t oc_blank;        /* 上电/唤醒后单组超限故障的 blanking 步数（5 步 = 1s，防冷启动浪涌误触发） */
} App;

void control_init(App *app);
void control_power_on(App *app);    /* 长按开机：默认 160℃，等离子开 */
void control_power_off(App *app);   /* 长按关机 / 30 分钟超时关机 */
void control_enter_sleep(App *app); /* 10 分钟无操作进休眠 */
void control_wake(App *app);        /* 休眠中任意短按唤醒，恢复休眠前档位 */
void control_enter_fault(App *app, Fault fault); /* 故障锁存：PWM 全关、ION 关 */
void control_key_event(App *app, KeyEvent ev);
void control_tick_5ms(App *app);    /* 每 5ms：按键扫描 + 无操作计时 + 呼吸灯/快闪 */
void control_step_200ms(App *app);  /* 每 200ms：采样 + PI + 功率限幅 + LED + 充电器轮询 */
bool control_should_sleep(App *app); /* 关机态、未插电、空闲 ≥5s → 主循环可进 SLEEP1 */

#ifdef __cplusplus
}
#endif

#endif /* CONTROL_H */
