/*
 * 无线直发梳固件 — GPIO HAL hal_gpio.h v1.0
 *
 * 引脚依据：design-spec-v5.md §2（HT66F018 SOP-20，18/18 排满）。
 * 寄存器/位定义依据：HT66F018 数据手册 Rev 2.10（端口节、ACERL 节）。
 *
 * 引脚方向与电平（V5 §2）：
 *   LED1 PC0, LED2 PC1, LED3 PC2, LED4 PA0：输出，高=亮。
 *     （已核 connections.csv：LED 阳极经 470Ω 接 MCU 脚，阴极接 GND。）
 *   LED5 PA2, LED6 PA3, LED7 PB5：输出，高=亮（同上）。
 *   KEY PA1：输入，内部上拉（PAPU1=1），按下=低。
 *   NTC_PWR PB6：输出，低=Q3（AO3401 P-MOS）导通、NTC 上电；高=关断。
 *     （栅极另有 100kΩ 上拉，MCU 高阻时默认关断，V5 §6。）
 *   ION_EN PB4：输出，高=Q4（AO3400）导通、等离子开；低=关。
 *   PWM1 PA7 / PWM2 PB3：TM 输出脚，PWM 开时由 TMPC 交给 TM；
 *     PWM 关时切回 GPIO 并拉低（栅极另有 10kΩ 下拉，V5 §6，双保险）。
 *   I2C SCL PA6 / SDA PA5：开漏模拟，方向位切换（见 hal_i2c.c）。
 *   ADC 脚 PB0/AN0, PB1/AN1, PB2/AN2, PA4/AN3：输入，ACERL 置 1。
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* LED 编号：0..6 对应 D1..D7（D1~D4 电量，D5~D7 档位） */
#define LED_BATT_1 0
#define LED_BATT_2 1
#define LED_BATT_3 2
#define LED_BATT_4 3
#define LED_GEAR_160 4
#define LED_GEAR_180 5
#define LED_GEAR_200 6
#define LED_COUNT 7

void hal_gpio_init(void);              /* 方向/上拉/ACERL/初始电平一次配好 */
void hal_led_set(uint8_t led, bool on);
void hal_led_all_off(void);
bool hal_key_pressed(void);            /* true=按键按下（PA1 低） */
void hal_ntc_power(bool on);           /* true=给 NTC 上电（PB6 拉低） */
void hal_ion_enable(bool on);          /* true=等离子开（PB4 置高） */

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
