/*
 * 无线直发梳固件 — GPIO HAL hal_gpio.c v1.0
 *
 * 寄存器/位定义依据：HT66F018 数据手册 Rev 2.10（端口节）。
 * PAC/PBC/PCC：1=输入，0=输出；PAPU：1=上拉使能；PAWU：1=唤醒使能。
 * ACERL：1=该脚为 ADC 输入（POR=0xFF，全部默认模拟输入，必须显式关掉
 * 非 ADC 脚）；ACE0=PB0/AN0，ACE1=PB1/AN1，ACE2=PB2/AN2，ACE3=PA4/AN3，
 * ACE4=PA5/AN4，ACE5=PA6/AN5，ACE6=PA7/AN6，ACE7=PB3/AN7。
 *
 * 本机配置（V5 §2）：
 *   PAC  = 0x72：PA7 输出（TP1，PWM 关时拉低），PA6/PA5 输入（I2C 开漏，
 *          方向位由 hal_i2c.c 切换），PA4 输入（AN3），PA3/PA2 输出（LED），
 *          PA1 输入（KEY），PA0 输出（LED）。
 *   PBC  = 0x07：PB6/PB5/PB4/PB3 输出，PB2/PB1/PB0 输入（AN2/AN1/AN0）。
 *   PCC  = 0x00：PC2/PC1/PC0 输出（LED）。
 *   PAPU = 0x02：仅 PA1（KEY）内部上拉。
 *   PAWU = 0x02：仅 PA1（KEY）可唤醒 HALT。
 *   ACERL= 0x0F：只开 AN0~AN3；AN4~AN7 脚作 I2C/TM 用，不开模拟输入。
 */

#include "hal_gpio.h"
#include "ht66f018_regs.h"

void hal_gpio_init(void)
{
    /* 先把输出数据清零（LED 熄、ION 关、NTC_PWR 关），再配方向，避免上电毛刺 */
    REG_PA = 0x00;
    REG_PB = 0x00;
    REG_PC = 0x00;
    REG_PAC = 0x72;
    REG_PBC = 0x07;
    REG_PCC = 0x00;
    REG_PAPU = 0x02;
    REG_PBPU = 0x00;
    REG_PCPU = 0x00;
    REG_PAWU = 0x02;
    REG_ACERL = 0x0F;
}

void hal_led_set(uint8_t led, bool on)
{
    /* LED 脚（V5 §2）：D1 PC0，D2 PC1，D3 PC2，D4 PA0，D5 PA2，D6 PA3，D7 PB5。
     * 阳极经 470Ω 接 MCU 脚、阴极接 GND：脚置高=亮。 */
    switch (led) {
        case LED_BATT_1: REG_WR(REG_PC, 0, on); break;
        case LED_BATT_2: REG_WR(REG_PC, 1, on); break;
        case LED_BATT_3: REG_WR(REG_PC, 2, on); break;
        case LED_BATT_4: REG_WR(REG_PA, 0, on); break;
        case LED_GEAR_160: REG_WR(REG_PA, 2, on); break;
        case LED_GEAR_180: REG_WR(REG_PA, 3, on); break;
        case LED_GEAR_200: REG_WR(REG_PB, 5, on); break;
        default: break;
    }
}

void hal_led_all_off(void)
{
    uint8_t i;
    for (i = 0; i < LED_COUNT; i++) hal_led_set(i, false);
}

bool hal_key_pressed(void)
{
    return !REG_GET(REG_PA, 1);   /* PA1：内部上拉，按下=低 */
}

void hal_ntc_power(bool on)
{
    /* PB6 驱 Q3（AO3401 P-MOS）栅极：低=导通上电，高=关断 */
    REG_WR(REG_PB, 6, !on);
}

void hal_ion_enable(bool on)
{
    /* PB4 驱 Q4（AO3400 N-MOS）栅极：高=导通（等离子开），低=关 */
    REG_WR(REG_PB, 4, on);
}
