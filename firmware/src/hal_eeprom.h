/*
 * 无线直发梳固件 — EEPROM HAL hal_eeprom.h v1.0
 *
 * 寄存器/流程依据：HT66F018 数据手册 Rev 2.10（EEPROM 节）。
 * EEA/EED 在 Bank0；EEC 在 Bank1 的 40H，只能经 MP1=40H、BP=01H 由 IAR1
 * 间接读写。EEC 位：WREN=3，WR=2，RDEN=1，RD=0。
 * 读：RDEN=1 → EEA=地址 → RD=1 → 轮询 RD=0 → 读 EED。
 * 写：EEA=地址、EED=数据 → EMI=0 → WREN=1、WR=1（两条连续指令，
 *     WREN/WR/RDEN/RD 不可在同一条指令里同时置 1）→ 轮询 WR=0。
 * 写前须保证 fSUB 时钟稳定（本机 fSUB=LIRC 常开）。
 *
 * 地址分配（64×8 位，00H~3FH）：
 *   0x00~0x01：NTC 两点标定 ADC@160℃（小端，默认值 1576）
 *   0x02~0x03：NTC 两点标定 ADC@200℃（小端，默认值 2345）
 *   0x04：标定有效标志 0xA5（否则用默认值；量产标定时由产测写入）
 *   0x05~0x3F：保留
 * 档位不存 EEPROM（用户确认⑥：开机默认 160℃，不记上次档位）。
 */

#ifndef HAL_EEPROM_H
#define HAL_EEPROM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EEPROM_ADDR_CAL_160_LO 0x00
#define EEPROM_ADDR_CAL_160_HI 0x01
#define EEPROM_ADDR_CAL_200_LO 0x02
#define EEPROM_ADDR_CAL_200_HI 0x03
#define EEPROM_ADDR_CAL_MAGIC  0x04
#define EEPROM_CAL_MAGIC       0xA5

#define EEPROM_CAL_160_DEFAULT 1576  /* V2 §5：160℃ 时 1.27V 对应 ADC 值 */
#define EEPROM_CAL_200_DEFAULT 2345  /* V2 §5：200℃ 时 1.89V 对应 ADC 值 */

bool hal_eeprom_read(uint8_t addr, uint8_t *value);
bool hal_eeprom_write(uint8_t addr, uint8_t value);
bool hal_eeprom_read_cal(int *adc_160, int *adc_200); /* 读标定值；无有效标志返回 false */
bool hal_eeprom_write_cal(int adc_160, int adc_200);  /* 产测用：写标定值 + 标志 */

#ifdef __cplusplus
}
#endif

#endif /* HAL_EEPROM_H */
