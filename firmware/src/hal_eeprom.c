/*
 * 无线直发梳固件 — EEPROM HAL hal_eeprom.c v1.0
 *
 * EEC 间接读写（数据手册 EEPROM 节）：
 *   读 EEC：BP=01H，MP1=40H，读 IAR1；
 *   写 EEC：BP=01H，MP1=40H，写 IAR1；操作完恢复 BP=00H（Bank0）。
 * 写操作超时按 100ms 计（EEPROM 写周期典型 2~4ms，手册未给确切值，
 * 轮询 WR 位是唯一可靠判据；超时即失败，不死等）。
 */

#include "hal_eeprom.h"
#include "ht66f018_regs.h"

#define EEPROM_POLL_LOOPS 20000u

static uint8_t eec_get(void)
{
    uint8_t v;
    REG_BP = 0x01;
    REG_MP1 = 0x40;
    v = REG_IAR1;
    REG_BP = 0x00;
    return v;
}

static void eec_set(uint8_t v)
{
    REG_BP = 0x01;
    REG_MP1 = 0x40;
    REG_IAR1 = v;
    REG_BP = 0x00;
}

bool hal_eeprom_read(uint8_t addr, uint8_t *value)
{
    uint16_t timeout = EEPROM_POLL_LOOPS;
    uint8_t eec;
    if (addr > 0x3F || value == 0) return false;
    /* RDEN=1（与 RD 不在同一条指令置 1，手册要求） */
    eec = eec_get();
    REG_CLR(eec, EEC_WR_BIT);
    REG_SET(eec, EEC_RDEN_BIT);
    eec_set(eec);
    REG_EEA = addr;
    /* RD=1：启动读周期 */
    eec = eec_get();
    REG_SET(eec, EEC_RD_BIT);
    eec_set(eec);
    /* 轮询 RD=0（硬件读周期结束自动清零） */
    while (1) {
        eec = eec_get();
        if (!REG_GET(eec, EEC_RD_BIT)) break;
        if (timeout-- == 0) return false;
    }
    *value = REG_EED;
    /* 关读使能 */
    eec = eec_get();
    REG_CLR(eec, EEC_RDEN_BIT);
    eec_set(eec);
    return true;
}

bool hal_eeprom_write(uint8_t addr, uint8_t value)
{
    uint16_t timeout = EEPROM_POLL_LOOPS;
    uint8_t eec;
    bool emi_was;
    if (addr > 0x3F) return false;
    REG_EEA = addr;
    REG_EED = value;
    /* 写前关总中断（手册要求），写周期启动后恢复原状态。
     * 本固件为轮询设计、EMI 恒为 0，故此处只是保存/恢复，不会擅自开中断。 */
    emi_was = REG_GET(REG_INTC0, INTC0_EMI_BIT);
    REG_CLR(REG_INTC0, INTC0_EMI_BIT);
    /* WREN=1，再 WR=1：两条连续指令 */
    eec = eec_get();
    REG_CLR(eec, EEC_WR_BIT);
    REG_SET(eec, EEC_WREN_BIT);
    eec_set(eec);
    eec = eec_get();
    REG_SET(eec, EEC_WR_BIT);
    eec_set(eec);
    if (emi_was) REG_SET(REG_INTC0, INTC0_EMI_BIT);
    /* 轮询 WR=0（硬件写周期结束自动清零） */
    while (1) {
        eec = eec_get();
        if (!REG_GET(eec, EEC_WR_BIT)) break;
        if (timeout-- == 0) {
            eec = eec_get();
            REG_CLR(eec, EEC_WREN_BIT);
            eec_set(eec);
            return false;
        }
    }
    /* 关写使能 */
    eec = eec_get();
    REG_CLR(eec, EEC_WREN_BIT);
    eec_set(eec);
    return true;
}

bool hal_eeprom_read_cal(int *adc_160, int *adc_200)
{
    uint8_t lo, hi, magic;
    if (adc_160 == 0 || adc_200 == 0) return false;
    if (!hal_eeprom_read(EEPROM_ADDR_CAL_MAGIC, &magic)) return false;
    if (magic != EEPROM_CAL_MAGIC) return false;
    if (!hal_eeprom_read(EEPROM_ADDR_CAL_160_LO, &lo)) return false;
    if (!hal_eeprom_read(EEPROM_ADDR_CAL_160_HI, &hi)) return false;
    *adc_160 = (int)((uint16_t)hi << 8 | lo);
    if (!hal_eeprom_read(EEPROM_ADDR_CAL_200_LO, &lo)) return false;
    if (!hal_eeprom_read(EEPROM_ADDR_CAL_200_HI, &hi)) return false;
    *adc_200 = (int)((uint16_t)hi << 8 | lo);
    /* 合理性：160℃ 标定值须小于 200℃ 标定值，且在 12 位 ADC 范围内 */
    if (*adc_160 <= 0 || *adc_200 <= *adc_160 || *adc_200 > 4095) return false;
    return true;
}

bool hal_eeprom_write_cal(int adc_160, int adc_200)
{
    if (adc_160 <= 0 || adc_200 <= adc_160 || adc_200 > 4095) return false;
    if (!hal_eeprom_write(EEPROM_ADDR_CAL_160_LO, (uint8_t)(adc_160 & 0xFF))) return false;
    if (!hal_eeprom_write(EEPROM_ADDR_CAL_160_HI, (uint8_t)((adc_160 >> 8) & 0xFF))) return false;
    if (!hal_eeprom_write(EEPROM_ADDR_CAL_200_LO, (uint8_t)(adc_200 & 0xFF))) return false;
    if (!hal_eeprom_write(EEPROM_ADDR_CAL_200_HI, (uint8_t)((adc_200 >> 8) & 0xFF))) return false;
    if (!hal_eeprom_write(EEPROM_ADDR_CAL_MAGIC, EEPROM_CAL_MAGIC)) return false;
    return true;
}
