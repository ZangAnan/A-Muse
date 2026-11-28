/*
 * 无线直发梳固件 — ADC HAL hal_adc.c v1.0
 *
 * 转换流程（数据手册 A/D 转换器节）：
 *   1) ADCR0 的 ACS2~0 选通道；
 *   2) START 位 0→1→0 启动转换（置 1 复位 ADC 并使 EOCB=1，拉回 0 开始转换）；
 *   3) 轮询 EOCB，变 0 即转换结束；
 *   4) ADRFS=1（右对齐）时读数 = (ADRH & 0x0F) << 8 | ADRL。
 *
 * 电流采样分辨率：10mΩ 采样电阻，12 位 ADC（3.3V 满量程）→
 * 1 LSB = 3.3V/4095/0.01Ω ≈ 80mA。5.5A 故障阈值对应 ADC ≈ 68，
 * 容差 ±1 LSB ≈ ±80mA；故障判定另有连续 2 步确认（见 control.c），
 * 避免单次采样毛刺误触发。
 */

#include "hal_adc.h"
#include "hal_gpio.h"
#include "ht66f018_regs.h"

/* NTC 上电后等待建立时间：10nF 滤波 + 分压网络，2ms 足够（200ms 步进内）。 */
#define NTC_SETTLE_LOOPS 3000

static void delay_loops(uint16_t n)
{
    /* 纯软件延时环。12MHz 下每圈约 4 指令周期（≈1.3µs），仅作 ms 级粗延时，
     * 不用于精确时序。目标构建与 gcc 自测行为一致（自测不考核绝对时间）。 */
    volatile uint16_t i;
    for (i = 0; i < n; i++) { /* 空循环 */ }
}

void hal_adc_init(void)
{
    REG_CLR(REG_ADCR0, ADCR0_ADOFF_BIT);  /* ADOFF=0：ADC 上电 */
    REG_SET(REG_ADCR0, ADCR0_ADRFS_BIT);  /* ADRFS=1：右对齐 */
    REG_CLR(REG_ADCR1, ADCR1_VREFS_BIT);  /* VREFS=0：内部 VDD 基准 */
    /* ADCK2~0 = 100：fSYS/16 = 750kHz */
    REG_CLR(REG_ADCR1, 2);
    REG_CLR(REG_ADCR1, 1);
    REG_SET(REG_ADCR1, 0);
}

int hal_adc_read(uint8_t channel)
{
    uint16_t timeout = ADC_TIMEOUT_LOOPS;
    uint16_t result;

    /* 选通道：ACS2~0（ADCR0 bit2~0） */
    REG_WR(REG_ADCR0, 2, (channel >> 2) & 1u);
    REG_WR(REG_ADCR0, 1, (channel >> 1) & 1u);
    REG_WR(REG_ADCR0, 0, channel & 1u);
    /* START：0→1→0 */
    REG_SET(REG_ADCR0, ADCR0_START_BIT);
    REG_CLR(REG_ADCR0, ADCR0_START_BIT);
    /* 轮询 EOCB：1=转换中，0=结束 */
    while (REG_GET(REG_ADCR0, ADCR0_EOCB_BIT)) {
        if (timeout-- == 0) return -1;
    }
    result = (uint16_t)((REG_ADRH & 0x0Fu) << 8) | REG_ADRL;
    return (int)result;
}

int hal_adc_read_vbat_mv(void)
{
    int adc = hal_adc_read(ADC_CH_VBAT);
    if (adc < 0) return -1;
    /* VBAT = ADC/4095 × 3.3V × (200k+100k)/100k = ADC × 9900 / 4095 mV */
    return (int)((long)adc * 9900L / 4095L);
}

int hal_adc_read_current_x10(uint8_t channel)
{
    int adc = hal_adc_read(channel);
    if (adc < 0) return -1;
    /* I = ADC/4095 × 3.3V / 0.01Ω；0.1A 单位：I_x10 = ADC × 3300 / 4095 */
    return (int)((long)adc * 3300L / 4095L);
}

int hal_adc_read_ntc(void)
{
    int adc;
    hal_ntc_power(true);              /* PB6 拉低：Q3 导通，NTC 上电 */
    delay_loops(NTC_SETTLE_LOOPS);    /* 等分压建立（约 2ms 量级） */
    adc = hal_adc_read(ADC_CH_NTC);
    hal_ntc_power(false);             /* 立即断电，减小自热与功耗 */
    return adc;
}

int hal_adc_read_ntc_median3(void)
{
    int a, b, c, tmp;
    a = hal_adc_read_ntc();
    if (a < 0) return -1;
    b = hal_adc_read_ntc();
    if (b < 0) return -1;
    c = hal_adc_read_ntc();
    if (c < 0) return -1;
    /* 三值取中（冒泡两次即够） */
    if (a > b) { tmp = a; a = b; b = tmp; }
    if (b > c) { tmp = b; b = c; c = tmp; }
    if (a > b) { tmp = a; a = b; b = tmp; }
    return b;
}
