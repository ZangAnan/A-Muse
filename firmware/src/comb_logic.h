/*
 * 无线直发梳固件 — 可移植逻辑核 comb_logic.h v1.0
 *
 * 与硬件无关的全部逻辑：温度查表、电量灯、功率分配、故障判定、
 * 增量 PI 控温、无操作休眠/关机计时、呼吸灯、状态机。
 * 本文件只用标准 C（stdint.h / stdbool.h），在 Linux 上用 gcc 自测，
 * 移植到 HT-IDE3000 时原样使用，不改。
 *
 * 需求依据：firmware-functional-spec-draft.md v1.0（2026-11-28 用户确认 6 点，
 * 2026-11-28 08:00 补充：休眠时档位灯全呼吸、关机计时自最后一次按键起算）。
 * 硬件依据：design-spec-v5.md（HT66F018 引脚逐脚定版）。
 *
 * 与骨架 firmware-logic-skeleton.c 的两处有意改动（用户 2026-11-28 确认）：
 *  1) check_fault() 不再把“双组合计 >7.5A”判故障——合计 7.5A 只作功率限幅，
 *     由 limit_total_current() 在占空比层面执行；故障只看任一组 >5.5A。
 *  2) comb_init() 不再接受“上次档位”——开机永远默认 160℃，不记档位。
 */

#ifndef COMB_LOGIC_H
#define COMB_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- 1. 档位 / 温度 / 电量 ---------- */
#define GEAR_160 160
#define GEAR_180 180
#define GEAR_200 200
#define GEAR_DEFAULT GEAR_160   /* 用户确认⑥：开机默认低档位，不记上次档位 */

#define OVERTEMP_C 220
#define BATTERY_SHUTDOWN_MV 6200
#define LOW_BATT_MV 6600        /* 用户确认④：≤6.6V 视为电量 <20%，暂定值，样机再标 */

/* NTC 10k B3950 + 100Ω 下臂，3.3V 供电，12 位 ADC（满量程 4095 = 3.3V） */
int adc_to_temp_c(int adc);
/* 两点标定版：cal_160/cal_200 为 EEPROM 标定的 ADC 值（160℃/200℃），
 * 两点间线性插值、两端同斜率外推。无有效标定时用默认值 1576/2345。 */
int adc_to_temp_c_cal(int adc, int cal_160, int cal_200);
int battery_leds_mv(int vbat_mv);   /* 返回应亮的电量灯数 0..4 */

/* ---------- 2. 功率分配（V3 §3，V5 §2） ---------- */
#define HEAT1_MAX_W  40             /* 组 1 MCH 1.8Ω */
#define HEAT2_MAX_W  15             /* 组 2 MCH 3.6Ω，平均恒 15W */
#define HEAT1_R_MOHM 1800          /* 组 1 热态阻值 mΩ */
#define HEAT2_R_MOHM 3600          /* 组 2 热态阻值 mΩ */
#define TOTAL_CURRENT_LIMIT_MA 7500 /* 双组合计限流 7.5A：只作功率限幅，不判故障 */
#define HEAT_CURRENT_FAULT_A_X10 55 /* 用户确认⑤：任一组 >5.5A 即故障锁存 */

typedef struct {
    bool plugged_in;    /* 经 BQ25713 I2C 回读 AC_STAT，非 GPIO */
    bool low_battery;   /* vbat <= 6600mV（暂定） */
    int  vbat_mv;
    int  temp_c;
} PowerInput;

/* 返回两组占空比上限（0..1000 = 0..100.0%）。不插电时组 2 为 0。 */
void power_limits(const PowerInput *in, int *duty1_max, int *duty2_max);

/* 组 2 恒 15W：按 VBAT 实时限占空比（满电 8.4V 时约 765‰，V3 §1）。 */
int heat2_duty_for_15w(int vbat_mv);

/* 合计限流 7.5A（功率限幅，不判故障）：按实测两组电流等比压缩占空比。
 * i1_ma/i2_ma 为当前占空比下的实测电流（mA）；duty_want 为需求占空比。
 * 实测合计 ≤7.5A 时不限幅；超限时两组占空比同乘 7500/实测合计
 * （电流与占空比近似成正比，下一步重测再压，两步内收敛；单组 5.5A
 * 故障是硬兜底）。启动瞬间实测≈0 不限幅——冷启动浪涌见评审报告。 */
void limit_total_current(int i1_ma, int i2_ma, int duty1_want, int duty2_want,
                         int *duty1_out, int *duty2_out);

/* ---------- 3. 故障判定（V1 §5/§7；用户确认⑤：只看单组 >5.5A） ---------- */
typedef enum {
    FAULT_NONE = 0,
    FAULT_NTC_SHORT,
    FAULT_NTC_OPEN_NORISE,   /* 升温段 10s 温度不升（NTC 开路/干烧/散热异常） */
    FAULT_OVERCURRENT,       /* 任一组 >5.5A */
    FAULT_OVERTEMP,          /* >220℃ */
    FAULT_LOW_BATT,          /* ≤6.2V */
    FAULT_CHG_CFG            /* BQ25713 I2C 配置回读校验失败（V3 规则：禁加热） */
} Fault;

/* i1/i2 单位 0.1A。NTC 开路（≈0V）不由本函数单点判定（冷态也接近 0V），
 * 靠状态机“升温 10s 不升温”合理性检查。 */
Fault check_fault(int adc_ntc, int temp_c, int i1_a_x10, int i2_a_x10, int vbat_mv);

/* ---------- 4. 增量 PI 控温 ---------- */
/* 起始参数（样机上按升温时间/过冲实测再调，见 README-firmware.md）：
 * 200ms 步进；Kp=30‰/℃，Ki=1‰/℃·步；输出 0..1000‰，带条件积分抗饱和。 */
typedef struct {
    int kp;           /* 比例系数，单位 ‰/℃：误差每变化 1℃，输出变化 kp‰ */
    int ki;           /* 积分系数，单位 ‰/(℃·步)：每 200ms 步进输出累加 ki×误差 */
    int prev_err_c;   /* 上一步误差（℃） */
    int out_permille; /* 当前输出 0..1000 */
} PiCtrl;

void pi_init(PiCtrl *pi);
int  pi_step(PiCtrl *pi, int target_c, int temp_c); /* 返回新输出占空比 0..1000‰ */

/* ---------- 5. 状态机 ---------- */
typedef enum {
    ST_OFF,          /* 关机：全部输出关，可进 SLEEP1（WDT 唤醒查充电） */
    ST_HEATING,      /* 升温段：全功率 */
    ST_REGULATING,   /* 恒温段：PI 控温 */
    ST_SLEEP,        /* 休眠：PWM 全关、ION 关；档位灯全呼吸、电量灯熄；短按唤醒 */
    ST_FAULT         /* 故障锁存：PWM 全关、ION 关、全部 LED 快闪；长按关机后重开 */
} State;

typedef struct {
    State state;
    int gear_c;          /* 160/180/200；开机默认 160，不记上次档位 */
    int no_rise_s;       /* 升温段温度 10s 不升即判故障（以 200ms 步进计，50 次） */
    int last_temp_c;
    PiCtrl pi;
} Comb;

void comb_init(Comb *c);                 /* 开机默认 160℃ */
bool comb_step(Comb *c, int temp_c, Fault fault); /* 每 200ms 调用；返回是否继续加热 */

/* ---------- 6. 无操作休眠/关机计时（用户确认②，计时自最后一次按键起算） ---------- */
/* 5ms 基准 tick。任意按键事件（按下/松开/短按/长按）都调 idle_key_activity() 清零。 */
#define IDLE_SLEEP_TICKS (120000u)   /* 10 分钟 = 600s / 5ms */
#define IDLE_OFF_TICKS   (360000u)   /* 30 分钟 = 1800s / 5ms */

typedef struct {
    uint32_t idle_ticks;  /* 自最后一次按键起的 5ms tick 数 */
} IdleTimer;

void idle_init(IdleTimer *t);
void idle_key_activity(IdleTimer *t);      /* 任意按键事件调用，清零计时 */
void idle_tick_5ms(IdleTimer *t);          /* 每 5ms 调用一次 */
bool idle_time_to_sleep(const IdleTimer *t); /* ≥10 分钟 */
bool idle_time_to_off(const IdleTimer *t);   /* ≥30 分钟 */

/* ---------- 7. 休眠呼吸灯（用户 2026-11-28 08:00 补充） ---------- */
/* 休眠时 D5/D6/D7 三灯同时呼吸：2s 周期，亮度三角波 0→满→0。
 * tick5ms 为自休眠起的 5ms tick 计数。返回 true=灯亮（软件 PWM 分时）。 */
bool sleep_breath_on(uint32_t tick5ms);

/* 故障快闪：2Hz（250ms 亮 / 250ms 灭），tick5ms 为 5ms tick 计数。 */
bool fault_blink_on(uint32_t tick5ms);

#ifdef __cplusplus
}
#endif

#endif /* COMB_LOGIC_H */
