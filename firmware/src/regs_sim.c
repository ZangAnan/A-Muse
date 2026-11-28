/*
 * gcc 自测用寄存器模拟层 regs_sim.c
 *
 * 仅在 -DCOMB_HOST_TEST 构建时编译：把 ht66f018_regs.h 引用的寄存器定义为
 * 普通 volatile 变量，并按数据手册 POR 复位值初始化（供 hal_* 单元测试用）。
 * 目标构建（HT-IDE）不编译本文件。
 */

#ifdef COMB_HOST_TEST

#include <stdint.h>
#include "ht66f018_regs.h"

volatile uint8_t sim_PA = 0xFF, sim_PAC = 0xFF, sim_PAPU = 0x00, sim_PAWU = 0x00;
volatile uint8_t sim_PB = 0x7F, sim_PBC = 0x7F, sim_PBPU = 0x00;
volatile uint8_t sim_PC = 0x07, sim_PCC = 0x07, sim_PCPU = 0x00;
volatile uint8_t sim_TMPC = 0x00;
volatile uint8_t sim_TM0C0 = 0x00, sim_TM0C1 = 0x00, sim_TM0DL = 0x00, sim_TM0DH = 0x00,
                 sim_TM0AL = 0x00, sim_TM0AH = 0x00, sim_TM0RP = 0x00;
volatile uint8_t sim_TM1C0 = 0x00, sim_TM1C1 = 0x00, sim_TM1DL = 0x00, sim_TM1DH = 0x00,
                 sim_TM1AL = 0x00, sim_TM1AH = 0x00, sim_TM1RPL = 0x00, sim_TM1RPH = 0x00;
volatile uint8_t sim_TM2C0 = 0x00, sim_TM2C1 = 0x00, sim_TM2DL = 0x00, sim_TM2DH = 0x00,
                 sim_TM2AL = 0x00, sim_TM2AH = 0x00, sim_TM2RP = 0x00;
volatile uint8_t sim_ADCR0 = 0x60, sim_ADCR1 = 0x00, sim_ACERL = 0xFF, sim_ADRL = 0x00, sim_ADRH = 0x00;
volatile uint8_t sim_EEC = 0x00, sim_EEA = 0x00, sim_EED = 0x00;
volatile uint8_t sim_WDTC = 0x53, sim_LVRC = 0x55, sim_CTRL = 0x00, sim_SMOD = 0x03, sim_STATUS = 0x00;
volatile uint8_t sim_INTC0 = 0x00, sim_INTC1 = 0x00, sim_INTC2 = 0x00;
volatile uint8_t sim_MFI0 = 0x00, sim_MFI1 = 0x00, sim_MFI2 = 0x00;
volatile uint8_t sim_BP = 0x00, sim_MP0 = 0x00, sim_MP1 = 0x00, sim_IAR0 = 0x00, sim_IAR1 = 0x00;

#endif /* COMB_HOST_TEST */
