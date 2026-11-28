/*
 * 无线直发梳固件 — BQ25713 充电管理驱动 bq25713.h v1.0
 *
 * 全部寄存器地址/位定义依据：TI BQ25713 数据手册 SLUSD83C Rev. C（2023-05），
 * 文件见 firmware/datasheets/BQ25713.pdf（Table 9-4 寄存器表，§9.6 各寄存器节）。
 *
 * 本机配置（V3/V5 §2）：
 *   I2C 7 位地址 0x6B（写 D6h，读 D7h）。
 *   ChargeOption0 0x01/0x00 = 0xE70E（POR 默认值，原样写回定版）：
 *     WDTMR_ADJ=11（175s 看门狗），PWM_FREQ=1（800kHz，配 2.2µH），
 *     EN_OOA=1，EN_IDPM=1，EN_LDO=1，CHRG_INHIBIT=0（充电使能）。
 *   ChargeCurrent 0x03/0x02 = 54×64mA = 3456mA ≈ 3.5A（写 0x0036）。
 *   MaxChargeVoltage 0x05/0x04 = 1050×8mV = 8400mV（2S 满电，写 0x041A）。
 *   IIN_HOST 0x0F/0x0E = 60×50mA = 3000mA（与 ILIM_HIZ 硬件 3.0A 一致，写 0x003C）。
 *   MinSystemVoltage 0x0D/0x0C 保持 POR 默认 6144mV（2S），不写。
 *   2 字节写：先 LSB、后 MSB（手册 §9.6：MSB 先行会被忽略）。
 *
 * 安全规则（V3）：初始化后读回 ChargeCurrent/MaxChargeVoltage 校验；
 * 校验失败 → bq_init() 返回 false，主程序据此禁加热（FAULT_CHG_CFG）。
 * 看门狗：175s 内未写 ChargeCurrent/MaxChargeVoltage 即暂停充电；
 * 主循环每 60s 调用 bq_refresh_watchdog() 重写 ChargeCurrent 续命。
 *
 * 状态读取：ChargerStatus 0x21/0x20（从 0x20 起读 2 字节自动递增）。
 *   0x21 bit7 AC_STAT：1=适配器已接（与 CHRG_OK 脚一致）；
 *   0x21 bit2 IN_FCHRG / bit1 IN_PCHRG：快充/预充中；
 *   0x20 故障位：bit7 ACOV，bit6 BATOC，bit5 ACOC，bit4 SYSOVP_STAT（R/W，
 *   写 0 清），bit3 SYS_SHORT（R/W，写 0 清），bit2 Latchoff，
 *   bit1 OTG_OVP，bit0 OTG_UVP；除 SYSOVP/SYS_SHORT 外读后自动清锁存。
 */

#ifndef BQ25713_H
#define BQ25713_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BQ25713_I2C_ADDR 0x6B

/* 寄存器地址（LSB 地址；2 字节寄存器从 LSB 起读/写，自动递增到 MSB） */
#define BQ_REG_CHARGE_OPTION0 0x00
#define BQ_REG_CHARGE_CURRENT 0x02
#define BQ_REG_MAX_CHARGE_VOLT 0x04
#define BQ_REG_MIN_SYS_VOLT  0x0C
#define BQ_REG_IIN_HOST      0x0E
#define BQ_REG_CHARGER_STATUS 0x20
#define BQ_REG_MANUFACTURER_ID 0x2E
#define BQ_REG_DEVICE_ID     0x2F

/* 本机配置值 */
#define BQ_CHARGE_OPTION0_VALUE 0xE70Eu
#define BQ_CHARGE_CURRENT_VALUE 0x0036u  /* 3456mA ≈ 3.5A */
#define BQ_MAX_CHARGE_VOLT_VALUE 0x041Au /* 8400mV */
#define BQ_IIN_HOST_VALUE       0x003Cu  /* 3000mA */

#define BQ_MANUFACTURER_ID_EXPECT 0x0040u

/* 状态位 */
#define BQ_STATUS_AC_STAT_BIT   7  /* 0x21 bit7 */
#define BQ_STATUS_IN_FCHRG_BIT  2  /* 0x21 bit2 */
#define BQ_STATUS_IN_PCHRG_BIT  1  /* 0x21 bit1 */
#define BQ_STATUS_FAULT_MASK    0x00FFu  /* 0x20 全字节均为故障/锁存位 */

bool     bq_init(void);                 /* 读 ManufacturerID + 写配置 + 读回校验 */
bool     bq_is_plugged(void);           /* AC_STAT（I2C 读失败返回上次状态） */
bool     bq_is_charging(void);          /* IN_FCHRG 或 IN_PCHRG */
uint16_t bq_read_status(void);          /* 原始 0x21/0x20（MSB<<8|LSB）；I2C 失败返回 0xFFFF */
bool     bq_fault_present(uint16_t status); /* 0x20 任一故障位为 1 */
bool     bq_refresh_watchdog(void);     /* 每 60s 重写 ChargeCurrent 续 175s 看门狗 */
bool     bq_last_ok(void);              /* 最近一次 I2C 通信是否成功 */

#ifdef __cplusplus
}
#endif

#endif /* BQ25713_H */
