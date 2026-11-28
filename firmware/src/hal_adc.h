/*
 * 无线直发梳固件 — ADC HAL hal_adc.h v1.0
 *
 * 寄存器/位定义依据：HT66F018 数据手册 Rev 2.10（A/D 转换器节）。
 * ADCR0：START=7（0→1→0 启动），EOCB=6（0=转换结束），ADOFF=5（0=上电），
 *        ADRFS=4（1=右对齐：ADRH[3:0]=D11~D8，ADRL=D7~D0），ACS2~0=2~0。
 * ADCR1：VREFS=4（0=内部 VDD 基准），ADCK2~0=2~0（100=fSYS/16）。
 * 通道（ACS2~0）：000=AN0，001=AN1，010=AN2，011=AN3。
 * ACERL 由 hal_gpio_init() 配为 0x0F（只开 AN0~AN3）。
 *
 * 采样对象（V5 §2）：
 *   AN0 NTC：10k B3950 + 100Ω 下臂，3.3V 供电；采样前 PB6 拉低给 NTC 上电
 *       （Q3 P-MOS），采样后立即关断（2ms/200ms 占空，减小自热与功耗）。
 *   AN1 VBAT：SYS 经 200k/100k 分压：VBAT(mV) = ADC × 9900 / 4095。
 *   AN2 HEAT_I1 / AN3 HEAT_I2：10mΩ 采样电阻：I(A) = ADC × 3.3 / 4095 / 0.01，
 *       即 0.1A 单位：I_x10 = ADC × 3300 / 4095（1 LSB ≈ 80mA，见 hal_adc.c）。
 */

#ifndef HAL_ADC_H
#define HAL_ADC_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ADC_CH_NTC   0  /* AN0 */
#define ADC_CH_VBAT  1  /* AN1 */
#define ADC_CH_HEAT1 2  /* AN2 */
#define ADC_CH_HEAT2 3  /* AN3 */

/* ADC 时钟 750kHz（fSYS/16）时单次转换约 22µs；超时按 1ms 计。 */
#define ADC_TIMEOUT_LOOPS 2000

void hal_adc_init(void);                 /* ADOFF=0 上电，ADRFS=1，VREFS=0，ADCK=fSYS/16 */
int  hal_adc_read(uint8_t channel);      /* 单次转换，返回 0..4095；超时返回 -1 */
int  hal_adc_read_vbat_mv(void);         /* AN1 → mV（200k/100k 分压） */
int  hal_adc_read_current_x10(uint8_t channel); /* AN2/AN3 → 0.1A（10mΩ 采样） */
int  hal_adc_read_ntc(void);             /* NTC 上电→采样→断电，返回 ADC 值；超时 -1 */
int  hal_adc_read_ntc_median3(void);     /* 3 次采样取中值（200ms 控制步进内调用） */

#ifdef __cplusplus
}
#endif

#endif /* HAL_ADC_H */
