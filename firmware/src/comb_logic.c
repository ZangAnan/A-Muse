/*
 * 无线直发梳固件 — 可移植逻辑核 comb_logic.c v1.0
 *
 * 全部逻辑与硬件无关，可在 Linux 上用 gcc 自测。
 * 需求依据：firmware-functional-spec-draft.md v1.0（2026-11-28 用户确认）。
 * 温度/电量/功率数值与骨架 firmware-logic-skeleton.c 一致（45 项自测已过），
 * 本文件在其基础上新增：增量 PI、休眠/关机计时、呼吸灯、合计 7.5A 限幅，
 * 并按用户确认⑤改掉合计超限判故障（只作限幅）。
 */

#include "comb_logic.h"

/* ---------- 1. 温度查表（V2 §5：10k B3950 + 100Ω 下臂，3.3V，12 位 ADC） ---------- */
static const struct { int temp_c; int adc; } kNtcTable[] = {
    {160, 1576},  /* 1.27V / 3.3V * 4095 */
    {180, 1973},  /* 1.59V */
    {200, 2345},  /* 1.89V */
};

int adc_to_temp_c(int adc)
{
    if (adc <= kNtcTable[0].adc) return 160 - (kNtcTable[0].adc - adc) / 20;
    if (adc >= kNtcTable[2].adc) return 200 + (adc - kNtcTable[2].adc) / 20;
    if (adc < kNtcTable[1].adc) {
        return 160 + (adc - kNtcTable[0].adc) * 20 / (kNtcTable[1].adc - kNtcTable[0].adc);
    }
    return 180 + (adc - kNtcTable[1].adc) * 20 / (kNtcTable[2].adc - kNtcTable[1].adc);
}

int adc_to_temp_c_cal(int adc, int cal_160, int cal_200)
{
    int span = cal_200 - cal_160;
    if (span <= 0) return adc_to_temp_c(adc);  /* 标定值非法：退回固定查表 */
    /* temp = 160 + (adc - cal_160) × 40 / span（整数运算，℃） */
    return 160 + (int)((long)(adc - cal_160) * 40L / (long)span);
}

int battery_leds_mv(int vbat_mv)
{
    if (vbat_mv >= 7900) return 4;
    if (vbat_mv >= 7500) return 3;
    if (vbat_mv >= 7100) return 2;
    if (vbat_mv >= 6600) return 1;
    return 0; /* ≤6.4V 为 1 灯闪烁告警，≤6.2V 关机，见 check_fault() */
}

/* ---------- 2. 功率分配（V3 §3） ---------- */
void power_limits(const PowerInput *in, int *duty1_max, int *duty2_max)
{
    if (!in->plugged_in) {
        *duty1_max = 1000;  /* 组 1 全功率，PI 再按温度限 */
        *duty2_max = 0;     /* 不插电只开一组 */
        return;
    }
    if (in->low_battery) {
        /* 合计限 45W：先限辅助加热，等离子保留（V3/V4） */
        *duty1_max = 1000;  /* 组 1 40W */
        *duty2_max = 333;   /* 组 2 约 5W，合计 45W（40+5） */
        return;
    }
    *duty1_max = 1000;
    *duty2_max = 1000;      /* 组 2 再按 VBAT 限平均 15W，见 heat2_duty_for_15w() */
}

int heat2_duty_for_15w(int vbat_mv)
{
    /* P = V^2 / R * duty, R=3.6Ω，目标 15W → duty(‰) = 54000/V^2（V 以伏计）。
     * 用 x10 整数运算：v_volt_x10 = V*10（如 84 表示 8.4V），
     * duty = 54000*100 / (v_volt_x10^2)。满电 8.4V → 约 765‰，与 V3 §1 约 77% 一致。 */
    long v_volt_x10 = vbat_mv / 100;
    long duty = 54000L * 100L / (v_volt_x10 * v_volt_x10);
    if (duty > 1000) duty = 1000;
    if (duty < 0) duty = 0;
    return (int)duty;
}

void limit_total_current(int i1_ma, int i2_ma, int duty1_want, int duty2_want,
                         int *duty1_out, int *duty2_out)
{
    long total_ma = (long)i1_ma + (long)i2_ma;
    if (total_ma <= TOTAL_CURRENT_LIMIT_MA) {
        *duty1_out = duty1_want;
        *duty2_out = duty2_want;
        return;
    }
    /* 超限：两组占空比同乘 7500/实测合计（整数运算，先乘后除保精度）。 */
    *duty1_out = (int)((long)duty1_want * TOTAL_CURRENT_LIMIT_MA / total_ma);
    *duty2_out = (int)((long)duty2_want * TOTAL_CURRENT_LIMIT_MA / total_ma);
    if (*duty1_out < 0) *duty1_out = 0;
    if (*duty2_out < 0) *duty2_out = 0;
}

/* ---------- 3. 故障判定（用户确认⑤：只看任一组 >5.5A） ---------- */
Fault check_fault(int adc_ntc, int temp_c, int i1_a_x10, int i2_a_x10, int vbat_mv)
{
    if (adc_ntc >= 4000) return FAULT_NTC_SHORT;      /* NTC 短路 ≈3.3V */
    if (temp_c > OVERTEMP_C) return FAULT_OVERTEMP;
    /* 用户确认⑤：任一组 >5.5A 即故障；合计 7.5A 不单独判故障（只作功率限幅）。 */
    if (i1_a_x10 > HEAT_CURRENT_FAULT_A_X10) return FAULT_OVERCURRENT;
    if (i2_a_x10 > HEAT_CURRENT_FAULT_A_X10) return FAULT_OVERCURRENT;
    if (vbat_mv <= BATTERY_SHUTDOWN_MV) return FAULT_LOW_BATT;
    return FAULT_NONE;
    /* NTC 开路（≈0V）另需“加热后温度无变化”合理性检查：见 comb_step() 升温超时，
       不在此单点判定（冷态也接近 0V，V2 §5）。 */
}

/* ---------- 4. 增量 PI 控温 ---------- */
#define PI_KP_DEFAULT 30   /* ‰/℃ */
#define PI_KI_DEFAULT 1    /* ‰/(℃·步)，步进 200ms：5℃ 误差时每步 +5‰，约 +25‰/s，缓慢消除稳态误差 */

void pi_init(PiCtrl *pi)
{
    pi->kp = PI_KP_DEFAULT;
    pi->ki = PI_KI_DEFAULT;
    pi->prev_err_c = 0;
    pi->out_permille = 1000;   /* 升温段起始全功率 */
}

int pi_step(PiCtrl *pi, int target_c, int temp_c)
{
    int err = target_c - temp_c;
    int delta;
    int out;

    /* 增量式 PI：Δu = Kp·(e - e_prev) + Ki·e；输出钳在 0..1000‰。
     * 条件积分抗饱和：输出已饱和且误差仍往饱和方向推时，本步不积分。 */
    delta = pi->kp * (err - pi->prev_err_c);
    out = pi->out_permille + delta;
    if (!((out >= 1000 && err > 0) || (out <= 0 && err < 0))) {
        out += pi->ki * err;
    }
    if (out > 1000) out = 1000;
    if (out < 0) out = 0;
    pi->prev_err_c = err;
    pi->out_permille = out;
    return out;
}

/* ---------- 5. 状态机 ---------- */
void comb_init(Comb *c)
{
    c->state = ST_OFF;
    c->gear_c = GEAR_DEFAULT;   /* 用户确认⑥：开机默认 160℃，不记上次档位 */
    c->no_rise_s = 0;
    c->last_temp_c = 25;
    pi_init(&c->pi);
}

bool comb_step(Comb *c, int temp_c, Fault fault)
{
    if (fault != FAULT_NONE) { c->state = ST_FAULT; return false; }
    if (c->state == ST_OFF || c->state == ST_FAULT || c->state == ST_SLEEP) return false;
    if (temp_c >= c->gear_c - 3) c->state = ST_REGULATING;
    else c->state = ST_HEATING;
    if (c->state == ST_HEATING) {
        if (temp_c <= c->last_temp_c) {
            if (++c->no_rise_s >= 50) { c->state = ST_FAULT; return false; }
        } else {
            c->no_rise_s = 0; /* 50 次 × 200ms = 10s（V1 §5） */
        }
    }
    c->last_temp_c = temp_c;
    return true;
}

/* ---------- 6. 无操作休眠/关机计时 ---------- */
void idle_init(IdleTimer *t)
{
    t->idle_ticks = 0;
}

void idle_key_activity(IdleTimer *t)
{
    t->idle_ticks = 0;
}

void idle_tick_5ms(IdleTimer *t)
{
    if (t->idle_ticks < 0xFFFFFFFFu) t->idle_ticks++;
}

bool idle_time_to_sleep(const IdleTimer *t)
{
    return t->idle_ticks >= IDLE_SLEEP_TICKS;
}

bool idle_time_to_off(const IdleTimer *t)
{
    return t->idle_ticks >= IDLE_OFF_TICKS;
}

/* ---------- 7. 休眠呼吸灯 / 故障快闪 ---------- */
bool sleep_breath_on(uint32_t tick5ms)
{
    /* 2s 周期 = 400 个 5ms tick；亮度三角波 0→10→0，每档 20 tick（100ms）；
     * 每档内用 20 tick 分时：亮 level×2 个 tick（level 0..10）。 */
    uint32_t phase = tick5ms % 400u;
    uint32_t level = (phase < 200u) ? (phase / 20u) : ((400u - phase) / 20u);
    uint32_t sub = tick5ms % 20u;
    return sub < level * 2u;
}

bool fault_blink_on(uint32_t tick5ms)
{
    /* 2Hz：250ms 亮 / 250ms 灭 = 50 tick 亮 / 50 tick 灭。 */
    return (tick5ms % 100u) < 50u;
}
