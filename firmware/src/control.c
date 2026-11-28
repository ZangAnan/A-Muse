/*
 * 无线直发梳固件 — 应用控制层 control.c v1.0
 *
 * 需求依据：firmware-functional-spec-draft.md v1.0（2026-11-28 用户确认 6 点
 * 及 08:00 补充：休眠档位灯全呼吸、关机计时自最后一次按键起算）。
 */

#include "control.h"
#include "hal_gpio.h"
#include "hal_adc.h"
#include "hal_pwm.h"
#include "hal_eeprom.h"
#include "hal_sleep.h"
#include "bq25713.h"

#define CHG_POLL_STEPS 25u    /* 25×200ms = 5s 轮询一次充电器 */
#define BQ_WDT_REFRESH_STEPS 300u /* 300×200ms = 60s 续一次 BQ 看门狗（175s 上限） */

/* ---------- LED 显示 ---------- */
static void leds_heating(App *app)
{
    int n = battery_leds_mv(app->vbat_mv);
    hal_led_set(LED_GEAR_160, app->comb.gear_c == GEAR_160);
    hal_led_set(LED_GEAR_180, app->comb.gear_c == GEAR_180);
    hal_led_set(LED_GEAR_200, app->comb.gear_c == GEAR_200);
    if (app->vbat_mv <= 6400) {
        /* ≤6.4V：D1 以 2Hz 闪烁告警（V2 §5），其余电量灯熄 */
        hal_led_set(LED_BATT_1, fault_blink_on(app->tick_count));
        hal_led_set(LED_BATT_2, false);
        hal_led_set(LED_BATT_3, false);
        hal_led_set(LED_BATT_4, false);
    } else {
        hal_led_set(LED_BATT_1, n >= 1);
        hal_led_set(LED_BATT_2, n >= 2);
        hal_led_set(LED_BATT_3, n >= 3);
        hal_led_set(LED_BATT_4, n >= 4);
    }
}

static void leds_charging(App *app)
{
    /* 关机态插电：已充满格数常亮，下一格 2Hz 闪烁；满格 4 灯全亮。档位灯全熄。 */
    int n = battery_leds_mv(app->vbat_mv);
    bool blink = fault_blink_on(app->tick_count);
    hal_led_set(LED_BATT_1, n >= 1 || (n == 0 && blink));
    hal_led_set(LED_BATT_2, n >= 2 || (n == 1 && blink));
    hal_led_set(LED_BATT_3, n >= 3 || (n == 2 && blink));
    hal_led_set(LED_BATT_4, n >= 4 || (n == 3 && blink));
    hal_led_set(LED_GEAR_160, false);
    hal_led_set(LED_GEAR_180, false);
    hal_led_set(LED_GEAR_200, false);
}

static void leds_sleep_breath(App *app)
{
    /* 休眠：D5/D6/D7 三灯同时呼吸（用户 2026-11-28 08:00 补充），电量灯全熄。 */
    bool on = sleep_breath_on(app->sleep_ticks);
    hal_led_set(LED_GEAR_160, on);
    hal_led_set(LED_GEAR_180, on);
    hal_led_set(LED_GEAR_200, on);
    hal_led_set(LED_BATT_1, false);
    hal_led_set(LED_BATT_2, false);
    hal_led_set(LED_BATT_3, false);
    hal_led_set(LED_BATT_4, false);
}

static void leds_fault_blink(App *app)
{
    /* 故障锁存：7 灯全部 2Hz 快闪。 */
    bool on = fault_blink_on(app->tick_count);
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) hal_led_set(i, on);
}

/* ---------- 状态转移 ---------- */
void control_init(App *app)
{
    comb_init(&app->comb);
    idle_init(&app->idle);
    key_init(&app->key);
    app->fault = FAULT_NONE;
    /* NTC 两点标定：EEPROM 有有效值用标定值，否则用默认值（V2 §5） */
    if (!hal_eeprom_read_cal(&app->cal_160, &app->cal_200)) {
        app->cal_160 = EEPROM_CAL_160_DEFAULT;
        app->cal_200 = EEPROM_CAL_200_DEFAULT;
    }
    app->chg_ok = false;
    app->plugged_in = false;
    app->low_batt = false;
    app->vbat_mv = 0;
    app->temp_c = 25;
    app->i1_x10 = 0;
    app->i2_x10 = 0;
    app->bq_status = 0;
    app->sleep_ticks = 0;
    app->tick_count = 0;
    app->off_ticks = 0;
    app->control_div = 0;
    app->chg_poll_div = 0;
    app->wdt_div = 0;
    app->oc_confirm = 0;
    app->oc_blank = 0;
}

void control_power_on(App *app)
{
    /* 用户确认⑥：开机默认 160℃（comb_init 已设），不读上次档位。 */
    comb_init(&app->comb);
    app->comb.state = ST_HEATING;
    app->fault = FAULT_NONE;
    app->oc_confirm = 0;
    app->oc_blank = 5;   /* 上电后 1s 内不判单组超限（冷态 MCH 阻值偏小，启动浪涌可能短暂 >5.5A） */
    idle_init(&app->idle);
    app->off_ticks = 0;
    hal_ion_enable(true);   /* 用户确认③：等离子开机一直开 */
    leds_heating(app);
}

void control_power_off(App *app)
{
    hal_pwm_heat_off();
    hal_ion_enable(false);
    hal_led_all_off();
    app->comb.state = ST_OFF;
    app->fault = FAULT_NONE;
    app->oc_confirm = 0;
    app->off_ticks = 0;
}

void control_enter_sleep(App *app)
{
    hal_pwm_heat_off();     /* 停止加热 */
    hal_ion_enable(false);  /* 等离子关 */
    app->comb.state = ST_SLEEP;
    app->sleep_ticks = 0;
    leds_sleep_breath(app); /* 档位灯呼吸、电量灯熄（呼吸相位由 tick 推进） */
}

void control_wake(App *app)
{
    /* 任意短按唤醒：恢复休眠前档位（comb.gear_c 在休眠中未动），继续加热。
     * no_rise 计时清零（休眠中温度自然下降，不计入“升温不升”判定）；
     * 单组超限 blanking 1s（唤醒即全功率，冷板再加热同样有浪涌）。 */
    app->comb.no_rise_s = 0;
    app->oc_blank = 5;
    app->comb.state = ST_HEATING;  /* comb_step 会按实测温度再判升温/恒温 */
    hal_ion_enable(true);
    leds_heating(app);
}

void control_enter_fault(App *app, Fault fault)
{
    hal_pwm_heat_off();
    hal_ion_enable(false);
    app->comb.state = ST_FAULT;
    app->fault = fault;
    app->oc_confirm = 0;
    leds_fault_blink(app);
}

/* ---------- 按键事件 ---------- */
void control_key_event(App *app, KeyEvent ev)
{
    if (ev == KEY_EV_NONE) return;
    idle_key_activity(&app->idle);  /* 任意按键事件都清零无操作计时 */
    app->off_ticks = 0;

    switch (app->comb.state) {
        case ST_OFF:
            /* 关机态：长按 1.5s 开机（chg_ok=false 时禁加热，V3 规则） */
            if (ev == KEY_EV_LONG) {
                if (app->chg_ok) control_power_on(app);
                else control_enter_fault(app, FAULT_CHG_CFG);
            }
            break;
        case ST_HEATING:
        case ST_REGULATING:
            if (ev == KEY_EV_SHORT) {
                /* 短按换档：160→180→200→160；PI 积分清零防突变 */
                if (app->comb.gear_c == GEAR_160) app->comb.gear_c = GEAR_180;
                else if (app->comb.gear_c == GEAR_180) app->comb.gear_c = GEAR_200;
                else app->comb.gear_c = GEAR_160;
                pi_init(&app->comb.pi);
                leds_heating(app);
            } else if (ev == KEY_EV_LONG) {
                control_power_off(app);
            }
            break;
        case ST_SLEEP:
            /* 休眠中任意短按（PRESS 即唤醒，响应最快；LONG 随后会关机） */
            if (ev == KEY_EV_PRESS) control_wake(app);
            else if (ev == KEY_EV_LONG) control_power_off(app);
            break;
        case ST_FAULT:
            /* 故障锁存：只有长按能关机重开；短按忽略 */
            if (ev == KEY_EV_LONG) control_power_off(app);
            break;
        default:
            break;
    }
}

/* ---------- 5ms 滴答 ---------- */
void control_tick_5ms(App *app)
{
    KeyEvent ev;
    app->tick_count++;

    /* 按键扫描（PA1） */
    ev = key_scan(&app->key, hal_key_pressed());
    if (ev != KEY_EV_NONE) control_key_event(app, ev);

    /* 无操作计时（自最后一次按键起算） */
    idle_tick_5ms(&app->idle);
    if (app->comb.state == ST_OFF) {
        if (app->off_ticks < 0xFFFFFFFFu) app->off_ticks++;
    }

    switch (app->comb.state) {
        case ST_HEATING:
        case ST_REGULATING:
            /* 10 分钟无操作 → 休眠 */
            if (idle_time_to_sleep(&app->idle)) control_enter_sleep(app);
            break;
        case ST_SLEEP:
            app->sleep_ticks++;
            leds_sleep_breath(app);
            /* 30 分钟无操作（自最后一次按键起算，即休眠后再过 20 分钟）→ 关机 */
            if (idle_time_to_off(&app->idle)) control_power_off(app);
            break;
        case ST_FAULT:
            leds_fault_blink(app);
            break;
        case ST_OFF:
        default:
            break;
    }

    /* 每 40 个滴答（200ms）跑一次控制步进 */
    if (++app->control_div >= TICK_5MS_PER_CONTROL_STEP) {
        app->control_div = 0;
        control_step_200ms(app);
    }
}

/* ---------- 200ms 控制步进 ---------- */
void control_step_200ms(App *app)
{
    int adc_ntc;
    Fault fault;
    PowerInput pw;
    int duty1_max, duty2_max, duty1, duty2;
    int demand;

    hal_wdt_clear();   /* 每 200ms 喂一次 MCU 看门狗（8s 上限，裕量极大） */

    /* 充电器轮询（每 5s）：插电状态 + 故障位 + 60s 续一次 BQ 看门狗 */
    if (++app->chg_poll_div >= CHG_POLL_STEPS) {
        app->chg_poll_div = 0;
        if (app->chg_ok) {
            app->plugged_in = bq_is_plugged();
            app->bq_status = bq_read_status();
        }
    }
    if (++app->wdt_div >= BQ_WDT_REFRESH_STEPS) {
        app->wdt_div = 0;
        if (app->chg_ok) (void)bq_refresh_watchdog();
    }

    /* 电池电压每步都采（关机态充电显示也要用） */
    app->vbat_mv = hal_adc_read_vbat_mv();

    switch (app->comb.state) {
        case ST_OFF:
            /* 关机态：插电显示充电格数，不插电全熄（主循环 5s 后进 SLEEP1） */
            if (app->plugged_in) leds_charging(app);
            else hal_led_all_off();
            return;
        case ST_SLEEP:
            /* 休眠态：不采样、不加热；呼吸灯在 5ms tick 里推进 */
            return;
        case ST_FAULT:
            /* 故障态：快闪在 5ms tick 里推进 */
            return;
        case ST_HEATING:
        case ST_REGULATING:
        default:
            break;
    }

    /* --- 加热态：采样 → 故障判定 → PI → 功率限幅 → 输出 --- */
    app->low_batt = (app->vbat_mv > 0) && (app->vbat_mv <= LOW_BATT_MV);
    adc_ntc = hal_adc_read_ntc_median3();
    if (adc_ntc < 0) {
        /* ADC 超时：本次跳过控制（不误判），下步再采 */
        return;
    }
    app->temp_c = adc_to_temp_c_cal(adc_ntc, app->cal_160, app->cal_200);
    app->i1_x10 = hal_adc_read_current_x10(ADC_CH_HEAT1);
    app->i2_x10 = hal_adc_read_current_x10(ADC_CH_HEAT2);
    if (app->i1_x10 < 0) app->i1_x10 = 0;
    if (app->i2_x10 < 0) app->i2_x10 = 0;

    fault = check_fault(adc_ntc, app->temp_c, app->i1_x10, app->i2_x10, app->vbat_mv);
    if (fault == FAULT_OVERCURRENT) {
        if (app->oc_blank > 0) {
            /* 上电/唤醒后 1s 内：不判单组超限（冷启动浪涌），合计限幅仍生效 */
            fault = FAULT_NONE;
        } else if (++app->oc_confirm >= 2) {
            /* 单组超限连续 2 步（400ms）确认才锁存，防单次采样毛刺误触发 */
            control_enter_fault(app, FAULT_OVERCURRENT);
            return;
        } else {
            fault = FAULT_NONE;  /* 未确认前按无故障继续，但本步先停加热 */
            hal_pwm_heat_off();  /* 嫌疑步先停加热，确认后锁存，误报则下步恢复 */
            return;
        }
    }
    app->oc_confirm = 0;
    if (app->oc_blank > 0) app->oc_blank--;
    if (fault != FAULT_NONE) {
        control_enter_fault(app, fault);
        return;
    }

    /* 状态机：升温段 10s 不升温即故障（comb_step 内部判定） */
    if (!comb_step(&app->comb, app->temp_c, FAULT_NONE)) {
        if (app->comb.state == ST_FAULT) {
            control_enter_fault(app, FAULT_NTC_OPEN_NORISE);
        }
        return;
    }

    /* PI 需求占空比：升温段全功率，恒温段 PI 输出 */
    if (app->comb.state == ST_HEATING) demand = 1000;
    else demand = pi_step(&app->comb.pi, app->comb.gear_c, app->temp_c);

    /* 功率分配（V3）：组 1 上限，组 2 按插电/低电量限幅 + 恒 15W */
    pw.plugged_in = app->plugged_in;
    pw.low_battery = app->low_batt;
    pw.vbat_mv = app->vbat_mv;
    pw.temp_c = app->temp_c;
    power_limits(&pw, &duty1_max, &duty2_max);
    duty1 = demand;
    if (duty1 > duty1_max) duty1 = duty1_max;
    duty2 = demand;
    if (duty2 > duty2_max) duty2 = duty2_max;
    if (app->plugged_in && !app->low_batt && duty2 > 0) {
        int d15 = heat2_duty_for_15w(app->vbat_mv);
        if (duty2 > d15) duty2 = d15;
    }

    /* 合计限流 7.5A（功率限幅，不判故障，用户确认⑤）：按实测电流等比压缩 */
    limit_total_current(app->i1_x10 * 100, app->i2_x10 * 100, duty1, duty2, &duty1, &duty2);

    hal_pwm_heat1_set(duty1);
    hal_pwm_heat2_set(duty2);
    leds_heating(app);
}

bool control_should_sleep(App *app)
{
    /* 关机态、未插电、空闲 ≥5s → 主循环可进 SLEEP1（WDT 8s 唤醒查充电） */
    return app->comb.state == ST_OFF && !app->plugged_in &&
           app->off_ticks >= OFF_TO_SLEEP_TICKS;
}
