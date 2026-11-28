/*
 * 无线直发梳固件 — gcc 自测 comb_logic_test.c v1.0
 *
 * 在 Linux 上验证可移植逻辑核（comb_logic.c）、按键消抖（key.c）与
 * 控制层状态转移（control.c，配寄存器模拟层 regs_sim.c）。
 * 编译：gcc -Wall -Wextra -std=c99 -DCOMB_HOST_TEST -o comb_logic_test \
 *         comb_logic.c key.c comb_logic_test.c regs_sim.c \
 *         hal_gpio.c hal_adc.c hal_pwm.c hal_i2c.c hal_eeprom.c hal_sleep.c \
 *         bq25713.c control.c
 * 要求：零警告、全部 PASS。main.c 不参与链接（它含 main()，只在 HT-IDE 下用）。
 *
 * 本自测覆盖骨架 firmware-logic-skeleton.c 的 45 项（数值一致），并新增：
 * 两点标定换算、增量 PI、无操作休眠/关机计时、呼吸灯/快闪、单组超限故障
 * （合计 7.5A 不判故障）、合计限流、按键消抖/短按/长按、控制层状态转移
 * （开机默认 160℃、换档、休眠唤醒恢复档位、故障锁存）。
 */

#include <stdio.h>
#include "comb_logic.h"
#include "key.h"
#include "control.h"
#include "hal_gpio.h"
#include "hal_pwm.h"
#include "ht66f018_regs.h"

static int s_pass = 0, s_fail = 0;

#define CHECK(cond) do { \
    if (cond) { s_pass++; } \
    else { s_fail++; printf("FAIL line %d: %s\n", __LINE__, #cond); } \
} while (0)

/* ---------- A. 温度查表（骨架数值） ---------- */
static void test_temp_table(void)
{
    CHECK(adc_to_temp_c(1576) == 160);
    CHECK(adc_to_temp_c(1973) == 180);
    CHECK(adc_to_temp_c(2345) == 200);
    CHECK(adc_to_temp_c(1775) == 170);
    CHECK(adc_to_temp_c(2159) == 190);
    CHECK(adc_to_temp_c(1000) == 132);
    CHECK(adc_to_temp_c(3000) == 232);
}

/* ---------- B. 两点标定换算 ---------- */
static void test_temp_cal(void)
{
    CHECK(adc_to_temp_c_cal(1576, 1576, 2345) == 160);
    CHECK(adc_to_temp_c_cal(2345, 1576, 2345) == 200);
    CHECK(adc_to_temp_c_cal(1961, 1576, 2345) == 180);
    CHECK(adc_to_temp_c_cal(1973, 2000, 2000) == 180); /* 标定非法 → 退回固定表 */
    CHECK(adc_to_temp_c_cal(1500, 1600, 2300) == 155); /* 160+(1500-1600)*40/700 */
}

/* ---------- C. 电量灯 ---------- */
static void test_battery_leds(void)
{
    CHECK(battery_leds_mv(8400) == 4);
    CHECK(battery_leds_mv(7900) == 4);
    CHECK(battery_leds_mv(7800) == 3);
    CHECK(battery_leds_mv(7500) == 3);
    CHECK(battery_leds_mv(7400) == 2);
    CHECK(battery_leds_mv(7100) == 2);
    CHECK(battery_leds_mv(7000) == 1);
    CHECK(battery_leds_mv(6600) == 1);
    CHECK(battery_leds_mv(6500) == 0);
    CHECK(battery_leds_mv(6200) == 0);
}

/* ---------- D. 功率分配 ---------- */
static void test_power_limits(void)
{
    PowerInput in;
    int d1, d2;
    in.plugged_in = false; in.low_battery = false; in.vbat_mv = 7400; in.temp_c = 25;
    power_limits(&in, &d1, &d2);
    CHECK(d1 == 1000 && d2 == 0);
    in.plugged_in = true; in.low_battery = false;
    power_limits(&in, &d1, &d2);
    CHECK(d1 == 1000 && d2 == 1000);
    in.low_battery = true;
    power_limits(&in, &d1, &d2);
    CHECK(d1 == 1000 && d2 == 333);
    CHECK(heat2_duty_for_15w(8400) == 765);
    CHECK(heat2_duty_for_15w(7400) == 986);
    CHECK(heat2_duty_for_15w(6600) == 1000);
}

/* ---------- E. 合计限流（实测电流等比压缩） ---------- */
static void test_total_limit(void)
{
    int d1, d2;
    limit_total_current(4000, 2000, 1000, 765, &d1, &d2);
    CHECK(d1 == 1000 && d2 == 765);          /* 合计 6.0A，不限幅 */
    limit_total_current(5000, 3000, 1000, 765, &d1, &d2);
    CHECK(d1 == 937 && d2 == 717);           /* 合计 8.0A，等比压到 7.5A */
    limit_total_current(0, 0, 1000, 1000, &d1, &d2);
    CHECK(d1 == 1000 && d2 == 1000);         /* 启动瞬间无实测，不限幅 */
    limit_total_current(7500, 0, 800, 0, &d1, &d2);
    CHECK(d1 == 800 && d2 == 0);             /* 恰好 7.5A，不限幅 */
    limit_total_current(6000, 2000, 500, 500, &d1, &d2);
    CHECK(d1 == 468 && d2 == 468);           /* 合计 8.0A：500×7500/8000=468 */
}

/* ---------- F. 故障判定（用户确认⑤：只看单组 >5.5A） ---------- */
static void test_fault(void)
{
    CHECK(check_fault(1576, 180, 40, 20, 7400) == FAULT_NONE);
    CHECK(check_fault(4000, 180, 40, 20, 7400) == FAULT_NTC_SHORT);
    CHECK(check_fault(3999, 180, 40, 20, 7400) == FAULT_NONE);
    CHECK(check_fault(1576, 220, 40, 20, 7400) == FAULT_NONE);
    CHECK(check_fault(1576, 221, 40, 20, 7400) == FAULT_OVERTEMP);
    CHECK(check_fault(1576, 180, 55, 20, 7400) == FAULT_NONE);  /* 5.5A 整不判 */
    CHECK(check_fault(1576, 180, 56, 20, 7400) == FAULT_OVERCURRENT);
    CHECK(check_fault(1576, 180, 20, 56, 7400) == FAULT_OVERCURRENT);
    /* 合计 9.0A 但单组都不超 → 不判故障（只作功率限幅，用户确认⑤） */
    CHECK(check_fault(1576, 180, 50, 40, 7400) == FAULT_NONE);
    CHECK(check_fault(1576, 180, 40, 20, 6200) == FAULT_LOW_BATT);
    CHECK(check_fault(1576, 180, 40, 20, 6201) == FAULT_NONE);
}

/* ---------- G. 增量 PI ---------- */
static void test_pi(void)
{
    PiCtrl pi;
    int out;
    pi_init(&pi);
    CHECK(pi.out_permille == 1000 && pi.kp == 30 && pi.ki == 1);
    /* 大误差：首步即饱和 1000（升温段全功率） */
    out = pi_step(&pi, 160, 25);
    CHECK(out == 1000);
    /* 恒温：误差 0 且输出已在 500 时，输出基本不变（±Ki×0） */
    pi.out_permille = 500;
    pi.prev_err_c = 0;
    out = pi_step(&pi, 180, 180);
    CHECK(out == 500);
    /* 低于目标 5℃：每步 +Ki×5=5‰，且 P 项为 0（误差未变） */
    pi.out_permille = 500;
    pi.prev_err_c = 5;
    out = pi_step(&pi, 180, 175);
    CHECK(out == 505);
    /* 高于目标 5℃：每步 −5‰ */
    pi.out_permille = 500;
    pi.prev_err_c = -5;
    out = pi_step(&pi, 180, 185);
    CHECK(out == 495);
    /* 抗饱和：输出已 1000 且仍低于目标 → 不积分，不超 1000 */
    pi.out_permille = 1000;
    pi.prev_err_c = 10;
    out = pi_step(&pi, 180, 170);
    CHECK(out == 1000);
    /* 抗饱和下限：输出已 0 且仍高于目标 → 不积分，不低于 0 */
    pi.out_permille = 0;
    pi.prev_err_c = -10;
    out = pi_step(&pi, 180, 190);
    CHECK(out == 0);
}

/* ---------- H. 状态机 ---------- */
static void test_state_machine(void)
{
    Comb c;
    comb_init(&c);
    CHECK(c.state == ST_OFF && c.gear_c == 160);  /* 开机默认 160℃ */
    c.state = ST_HEATING;
    CHECK(comb_step(&c, 25, FAULT_NONE) == true);
    CHECK(c.state == ST_HEATING);
    CHECK(comb_step(&c, 158, FAULT_NONE) == true);
    CHECK(c.state == ST_REGULATING);              /* 160−3=157，158 已入恒温 */
    c.state = ST_HEATING;
    CHECK(comb_step(&c, 200, FAULT_NONE) == true);
    CHECK(c.state == ST_REGULATING);
    /* 升温 10s 不升温 → 故障（50 步 × 200ms） */
    comb_init(&c);
    c.state = ST_HEATING;
    c.last_temp_c = 25;
    {
        int i;
        bool ok = true;
        for (i = 0; i < 49; i++) ok = comb_step(&c, 25, FAULT_NONE);
        CHECK(ok == true && c.state == ST_HEATING);
        CHECK(comb_step(&c, 25, FAULT_NONE) == false);
        CHECK(c.state == ST_FAULT);
    }
    /* 故障输入 → 直接故障态 */
    comb_init(&c);
    c.state = ST_HEATING;
    CHECK(comb_step(&c, 180, FAULT_OVERTEMP) == false);
    CHECK(c.state == ST_FAULT);
    /* 关机/休眠态不加热 */
    comb_init(&c);
    CHECK(comb_step(&c, 25, FAULT_NONE) == false);
    c.state = ST_SLEEP;
    CHECK(comb_step(&c, 25, FAULT_NONE) == false);
}

/* ---------- I. 无操作休眠/关机计时 ---------- */
static void test_idle_timer(void)
{
    IdleTimer t;
    uint32_t i;
    idle_init(&t);
    CHECK(!idle_time_to_sleep(&t) && !idle_time_to_off(&t));
    for (i = 0; i < IDLE_SLEEP_TICKS - 1; i++) idle_tick_5ms(&t);
    CHECK(!idle_time_to_sleep(&t));
    idle_tick_5ms(&t);
    CHECK(idle_time_to_sleep(&t));
    CHECK(!idle_time_to_off(&t));   /* 10 分钟到休眠，未到 30 分钟关机 */
    for (i = 0; i < IDLE_OFF_TICKS - IDLE_SLEEP_TICKS - 1; i++) idle_tick_5ms(&t);
    CHECK(!idle_time_to_off(&t));
    idle_tick_5ms(&t);
    CHECK(idle_time_to_off(&t));
    /* 任意按键事件清零（计时自最后一次按键起算） */
    idle_key_activity(&t);
    CHECK(!idle_time_to_sleep(&t) && !idle_time_to_off(&t));
}

/* ---------- J. 呼吸灯 / 快闪 ---------- */
static void test_breath_blink(void)
{
    CHECK(sleep_breath_on(0) == false);    /* 周期起点：灭 */
    CHECK(sleep_breath_on(200) == true);   /* 周期中点（1s）：最亮 */
    CHECK(sleep_breath_on(399) == false);  /* 周期末尾：近灭 */
    CHECK(sleep_breath_on(400) == false);  /* 下一周期起点 */
    CHECK(sleep_breath_on(100) == true);   /* 上升段中途：亮 */
    CHECK(sleep_breath_on(300) == true);   /* 下降段中途：亮 */
    CHECK(sleep_breath_on(10) == false);   /* 上升初期：亮度 0，仍灭 */
    CHECK(fault_blink_on(0) == true);
    CHECK(fault_blink_on(49) == true);
    CHECK(fault_blink_on(50) == false);
    CHECK(fault_blink_on(99) == false);
    CHECK(fault_blink_on(100) == true);
}

/* ---------- K. 按键消抖 / 短按 / 长按 ---------- */
static void test_key(void)
{
    Key k;
    KeyEvent ev;
    uint16_t i;
    key_init(&k);
    /* 抖动 3 次（<20ms）不触发 */
    CHECK(key_scan(&k, true) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, true) == KEY_EV_NONE);
    /* 稳定按下 20ms → PRESS */
    CHECK(key_scan(&k, true) == KEY_EV_NONE);
    CHECK(key_scan(&k, true) == KEY_EV_NONE);
    CHECK(key_scan(&k, true) == KEY_EV_NONE);
    ev = key_scan(&k, true);
    CHECK(ev == KEY_EV_PRESS);
    /* 短按：300ms 后松开 → SHORT（松开时触发；变化采样后需再 4 拍才满 20ms） */
    for (i = 0; i < 60; i++) CHECK(key_scan(&k, true) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    ev = key_scan(&k, false);
    CHECK(ev == KEY_EV_SHORT);
    /* 长按：满 1.5s 触发 LONG（一次），松开后为 RELEASE */
    key_init(&k);
    for (i = 0; i < 4; i++) key_scan(&k, true);
    CHECK(key_scan(&k, true) == KEY_EV_PRESS);
    for (i = 0; i < KEY_LONG_TICKS - 1; i++) CHECK(key_scan(&k, true) == KEY_EV_NONE);
    CHECK(key_scan(&k, true) == KEY_EV_LONG);
    CHECK(key_scan(&k, true) == KEY_EV_NONE);  /* LONG 只触发一次 */
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    CHECK(key_scan(&k, false) == KEY_EV_NONE);
    ev = key_scan(&k, false);
    CHECK(ev == KEY_EV_RELEASE);  /* 已 LONG，松开不再是 SHORT */
}

/* ---------- L. 控制层状态转移（配寄存器模拟层） ---------- */
static void test_control(void)
{
    App app;
    /* 初始化：EEPROM 无标定标志（sim 全 0）→ 用默认值 */
    hal_gpio_init();
    REG_SET(REG_PA, 1);   /* 模拟按键松开：PA1 靠内部上拉为高（hal_gpio_init 把 PA 清零了） */
    hal_pwm_init();
    control_init(&app);
    CHECK(app.comb.state == ST_OFF);
    CHECK(app.cal_160 == 1576 && app.cal_200 == 2345);
    CHECK(app.comb.gear_c == 160);

    /* 开机：默认 160℃，等离子开（PB4=1） */
    app.chg_ok = true;
    control_power_on(&app);
    CHECK(app.comb.state == ST_HEATING);
    CHECK(app.comb.gear_c == 160);
    CHECK(REG_GET(REG_PB, 4) == true);   /* ION_EN 高 */

    /* 短按换档：160→180→200→160，PI 重置 */
    control_key_event(&app, KEY_EV_SHORT);
    CHECK(app.comb.gear_c == 180);
    control_key_event(&app, KEY_EV_SHORT);
    CHECK(app.comb.gear_c == 200);
    control_key_event(&app, KEY_EV_SHORT);
    CHECK(app.comb.gear_c == 160);

    /* 长按关机：PWM 全关、ION 关、LED 全熄 */
    control_key_event(&app, KEY_EV_LONG);
    CHECK(app.comb.state == ST_OFF);
    CHECK(REG_GET(REG_PB, 4) == false);
    CHECK(REG_GET(REG_TM1C0, TM_C0_ON_BIT) == false);
    CHECK(REG_GET(REG_TM2C0, TM_C0_ON_BIT) == false);

    /* 再开机 → 休眠：PWM 关、ION 关、档位灯呼吸、电量灯熄 */
    control_power_on(&app);
    app.comb.gear_c = 180;  /* 休眠前档位 180℃ */
    control_enter_sleep(&app);
    CHECK(app.comb.state == ST_SLEEP);
    CHECK(REG_GET(REG_PB, 4) == false);
    CHECK(REG_GET(REG_PC, 0) == false);  /* 电量灯 D1 熄 */
    /* 呼吸相位：刚进休眠（sleep_ticks=0）时 D5 熄；跑 200 个 tick（1s）
     * 到呼吸最亮点时 D5 亮；电量灯全程熄 */
    CHECK(REG_GET(REG_PA, 2) == false);  /* D5（PA2）在相位 0 熄 */
    {
        uint32_t i;
        for (i = 0; i < 200; i++) control_tick_5ms(&app);
    }
    CHECK(REG_GET(REG_PA, 2) == true);   /* D5 在相位 200（最亮）亮 */
    CHECK(REG_GET(REG_PA, 3) == true);   /* D6 同呼吸 */
    CHECK(REG_GET(REG_PB, 5) == true);   /* D7 同呼吸 */
    CHECK(REG_GET(REG_PC, 0) == false);  /* 电量灯仍熄 */
    CHECK(app.comb.gear_c == 180);  /* 休眠不改档位 */

    /* 唤醒：恢复休眠前档位 180℃，等离子开 */
    control_wake(&app);
    CHECK(app.comb.state == ST_HEATING);
    CHECK(app.comb.gear_c == 180);
    CHECK(REG_GET(REG_PB, 4) == true);

    /* 故障锁存：PWM 关、ION 关；长按关机后重开 */
    control_enter_fault(&app, FAULT_OVERCURRENT);
    CHECK(app.comb.state == ST_FAULT && app.fault == FAULT_OVERCURRENT);
    CHECK(REG_GET(REG_PB, 4) == false);
    control_key_event(&app, KEY_EV_SHORT);
    CHECK(app.comb.state == ST_FAULT);  /* 短按不能解故障 */
    control_key_event(&app, KEY_EV_LONG);
    CHECK(app.comb.state == ST_OFF);

    /* 充电配置失败时开机 → FAULT_CHG_CFG，禁加热 */
    app.chg_ok = false;
    control_key_event(&app, KEY_EV_LONG);
    CHECK(app.comb.state == ST_FAULT && app.fault == FAULT_CHG_CFG);
}

/* ---------- M. 控制层时序：10 分钟休眠 / 30 分钟关机（端到端） ---------- */
static void test_control_timing(void)
{
    App app;
    uint32_t i;
    hal_gpio_init();
    REG_SET(REG_PA, 1);   /* 模拟按键松开 */
    hal_pwm_init();
    control_init(&app);
    app.chg_ok = true;
    control_power_on(&app);
    CHECK(app.comb.state == ST_HEATING);
    /* 10 分钟无操作 → 休眠（模拟层 ADC 超时，控制步进空转，不影响计时） */
    for (i = 0; i < IDLE_SLEEP_TICKS; i++) control_tick_5ms(&app);
    CHECK(app.comb.state == ST_SLEEP);
    /* 再过 20 分钟（累计 30 分钟，自最后一次按键起算）→ 关机 */
    for (i = 0; i < IDLE_OFF_TICKS - IDLE_SLEEP_TICKS; i++) control_tick_5ms(&app);
    CHECK(app.comb.state == ST_OFF);
    /* 关机态、未插电、空闲 ≥5s → 可进 SLEEP1 */
    for (i = 0; i < OFF_TO_SLEEP_TICKS; i++) control_tick_5ms(&app);
    CHECK(control_should_sleep(&app) == true);
}

int main(void)
{
    printf("comb_logic_test v1.0\n");
    test_temp_table();
    test_temp_cal();
    test_battery_leds();
    test_power_limits();
    test_total_limit();
    test_fault();
    test_pi();
    test_state_machine();
    test_idle_timer();
    test_breath_blink();
    test_key();
    test_control();
    test_control_timing();
    printf("PASS: %d  FAIL: %d\n", s_pass, s_fail);
    if (s_fail == 0) printf("ALL TESTS PASSED\n");
    return s_fail == 0 ? 0 : 1;
}
