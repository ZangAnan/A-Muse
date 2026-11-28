/*
 * 无线直发梳固件 — BQ25713 驱动 bq25713.c v1.0
 *
 * 注意：ManufacturerID/DeviceID 为 2 字节寄存器，读法与 0x20 状态寄存器相同
 * （从 LSB 地址起读 2 字节，自动递增到 MSB；返回小端拼装）。
 */

#include "bq25713.h"
#include "hal_i2c.h"

static bool s_last_ok = false;
static bool s_plugged = false;

static bool bq_write16(uint8_t reg_lsb, uint16_t value)
{
    uint8_t buf[2];
    buf[0] = (uint8_t)(value & 0xFFu);        /* 先 LSB */
    buf[1] = (uint8_t)((value >> 8) & 0xFFu); /* 后 MSB */
    s_last_ok = hal_i2c_write(BQ25713_I2C_ADDR, reg_lsb, buf, 2);
    return s_last_ok;
}

static bool bq_read16(uint8_t reg_lsb, uint16_t *value)
{
    uint8_t buf[2];
    if (!hal_i2c_read(BQ25713_I2C_ADDR, reg_lsb, buf, 2)) {
        s_last_ok = false;
        return false;
    }
    *value = (uint16_t)((uint16_t)buf[1] << 8 | buf[0]);
    s_last_ok = true;
    return true;
}

bool bq_init(void)
{
    uint16_t id = 0, back = 0;

    /* 1) 认芯片：ManufacturerID 须为 0x0040（SLUSD83C §9.6.2.5） */
    if (!bq_read16(BQ_REG_MANUFACTURER_ID, &id)) return false;
    if (id != BQ_MANUFACTURER_ID_EXPECT) return false;

    /* 2) 写配置（LSB 先行） */
    if (!bq_write16(BQ_REG_CHARGE_OPTION0, BQ_CHARGE_OPTION0_VALUE)) return false;
    if (!bq_write16(BQ_REG_CHARGE_CURRENT, BQ_CHARGE_CURRENT_VALUE)) return false;
    if (!bq_write16(BQ_REG_MAX_CHARGE_VOLT, BQ_MAX_CHARGE_VOLT_VALUE)) return false;
    if (!bq_write16(BQ_REG_IIN_HOST, BQ_IIN_HOST_VALUE)) return false;

    /* 3) 读回校验：配置与写入不一致 → 充电不可信，禁加热（V3 规则） */
    if (!bq_read16(BQ_REG_CHARGE_CURRENT, &back)) return false;
    if (back != BQ_CHARGE_CURRENT_VALUE) return false;
    if (!bq_read16(BQ_REG_MAX_CHARGE_VOLT, &back)) return false;
    if (back != BQ_MAX_CHARGE_VOLT_VALUE) return false;

    /* 4) 初读一次状态，缓存插电状态 */
    (void)bq_is_plugged();
    return true;
}

bool bq_is_plugged(void)
{
    uint16_t status = bq_read_status();
    if (status == 0xFFFFu) return s_plugged;  /* I2C 失败：保持上次状态 */
    s_plugged = (status & (uint16_t)(1u << (BQ_STATUS_AC_STAT_BIT + 8))) != 0;
    return s_plugged;
}

bool bq_is_charging(void)
{
    uint16_t status = bq_read_status();
    if (status == 0xFFFFu) return false;
    return (status & (uint16_t)((1u << (BQ_STATUS_IN_FCHRG_BIT + 8)) |
                                (1u << (BQ_STATUS_IN_PCHRG_BIT + 8)))) != 0;
}

uint16_t bq_read_status(void)
{
    uint16_t status = 0;
    if (!bq_read16(BQ_REG_CHARGER_STATUS, &status)) return 0xFFFFu;
    return status;
}

bool bq_fault_present(uint16_t status)
{
    if (status == 0xFFFFu) return false;  /* I2C 失败不判故障（由 bq_last_ok 另行处理） */
    return (status & BQ_STATUS_FAULT_MASK) != 0;
}

bool bq_refresh_watchdog(void)
{
    /* 重写 ChargeCurrent（同值），175s 看门狗续命 */
    return bq_write16(BQ_REG_CHARGE_CURRENT, BQ_CHARGE_CURRENT_VALUE);
}

bool bq_last_ok(void)
{
    return s_last_ok;
}
