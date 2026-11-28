/*
 * 无线直发梳固件 — 软件 I2C 主机 hal_i2c.c v1.0
 *
 * 延时标定：fSYS=12MHz，1 指令周期 = 4 系统时钟 ≈ 0.333µs。
 * 延时环每圈约 4 周期（递增/比较/跳转），I2C_HALF_DELAY=15 圈 ≈ 5µs，
 * 对应 100kHz 半周期。样机上若示波器实测速率偏差大，改此一处即可。
 * （精确度要求不高：BQ25713 支持标准 100kHz 与快速 400kHz，见 SLUSD83C §9.5.1；
 *  本机用 100kHz，留足裕量。）
 *
 * 时钟拉伸：SCL 拉高后等 SCL 真变高（从机可能拉低 SCL 等待），超时 100 次即失败。
 * 总线恢复：初始化时若 SDA 为低，补 9 个 SCL 时钟把从机推出死锁，再发 STOP。
 */

#include "hal_i2c.h"
#include "ht66f018_regs.h"

#define SCL_BIT 6   /* PA6 */
#define SDA_BIT 5   /* PA5 */

#define I2C_HALF_DELAY 15u    /* ≈5µs @12MHz */
#define I2C_STRETCH_LOOPS 100u

static void i2c_delay_half(void)
{
    volatile uint8_t i;
    for (i = 0; i < I2C_HALF_DELAY; i++) { /* 空循环 */ }
}

static void scl_low(void)  { REG_CLR(REG_PAC, SCL_BIT); }  /* PAC=0：输出，PA 数据位恒 0 → 拉低 */
static void scl_high(void) { REG_SET(REG_PAC, SCL_BIT); }  /* PAC=1：输入，靠 R17 上拉拉高 */
static void sda_low(void)  { REG_CLR(REG_PAC, SDA_BIT); }
static void sda_high(void) { REG_SET(REG_PAC, SDA_BIT); }
static bool scl_is_high(void) { return REG_GET(REG_PA, SCL_BIT); }
static bool sda_is_high(void) { return REG_GET(REG_PA, SDA_BIT); }

/* SCL 拉高后等从机释放（时钟拉伸），超时返回 false */
static bool scl_wait_high(void)
{
    uint8_t n = I2C_STRETCH_LOOPS;
    scl_high();
    while (!scl_is_high()) {
        if (n-- == 0) return false;
    }
    return true;
}

static void i2c_start(void)
{
    sda_high();
    scl_high();
    i2c_delay_half();
    sda_low();          /* SCL 高时 SDA 高→低 = START */
    i2c_delay_half();
    scl_low();
}

static void i2c_stop(void)
{
    sda_low();
    scl_high();
    i2c_delay_half();
    sda_high();         /* SCL 高时 SDA 低→高 = STOP */
    i2c_delay_half();
}

/* 发一字节，返回从机 ACK（true=ACK，即 SDA 被拉低） */
static bool i2c_write_byte_raw(uint8_t byte)
{
    uint8_t i;
    bool ack;
    for (i = 0; i < 8; i++) {
        if (byte & 0x80u) sda_high(); else sda_low();  /* MSB 先行 */
        byte <<= 1;
        i2c_delay_half();
        if (!scl_wait_high()) return false;
        i2c_delay_half();
        scl_low();
    }
    /* 第 9 个时钟：释放 SDA 读 ACK */
    sda_high();
    i2c_delay_half();
    if (!scl_wait_high()) return false;
    ack = !sda_is_high();   /* 从机拉低 = ACK */
    i2c_delay_half();
    scl_low();
    return ack;
}

/* 读一字节；ack=true 发 ACK（继续读），false 发 NACK（最后一个字节） */
static uint8_t i2c_read_byte_raw(bool ack)
{
    uint8_t i, byte = 0;
    sda_high();   /* 释放 SDA，由从机驱动 */
    for (i = 0; i < 8; i++) {
        byte <<= 1;
        i2c_delay_half();
        if (!scl_wait_high()) return 0xFFu;
        if (sda_is_high()) byte |= 1u;
        i2c_delay_half();
        scl_low();
    }
    if (ack) sda_low(); else sda_high();
    i2c_delay_half();
    scl_wait_high();
    i2c_delay_half();
    scl_low();
    sda_high();
    return byte;
}

void hal_i2c_init(void)
{
    uint8_t i;
    /* 数据位恒为 0，方向位控制电平（见头文件说明） */
    REG_CLR(REG_PA, SCL_BIT);
    REG_CLR(REG_PA, SDA_BIT);
    sda_high();
    scl_high();
    i2c_delay_half();
    /* 总线恢复：SDA 被拉低时补 9 个时钟 */
    if (!sda_is_high()) {
        for (i = 0; i < 9; i++) {
            scl_low();
            i2c_delay_half();
            scl_high();
            i2c_delay_half();
        }
    }
    i2c_stop();
}

bool hal_i2c_write(uint8_t dev_addr7, uint8_t reg, const uint8_t *data, uint8_t len)
{
    uint8_t i;
    i2c_start();
    if (!i2c_write_byte_raw((uint8_t)((dev_addr7 << 1) | 0u))) { i2c_stop(); return false; }
    if (!i2c_write_byte_raw(reg)) { i2c_stop(); return false; }
    for (i = 0; i < len; i++) {
        if (!i2c_write_byte_raw(data[i])) { i2c_stop(); return false; }
    }
    i2c_stop();
    return true;
}

bool hal_i2c_read(uint8_t dev_addr7, uint8_t reg, uint8_t *data, uint8_t len)
{
    uint8_t i;
    i2c_start();
    if (!i2c_write_byte_raw((uint8_t)((dev_addr7 << 1) | 0u))) { i2c_stop(); return false; }
    if (!i2c_write_byte_raw(reg)) { i2c_stop(); return false; }
    i2c_start();   /* 重复 START（Repeated START，SLUSD83C 图 9-9） */
    if (!i2c_write_byte_raw((uint8_t)((dev_addr7 << 1) | 1u))) { i2c_stop(); return false; }
    for (i = 0; i < len; i++) {
        data[i] = i2c_read_byte_raw(i + 1u < len);  /* 最后一个字节发 NACK */
    }
    i2c_stop();
    return true;
}

bool hal_i2c_write_byte(uint8_t dev_addr7, uint8_t reg, uint8_t value)
{
    return hal_i2c_write(dev_addr7, reg, &value, 1);
}

bool hal_i2c_read_byte(uint8_t dev_addr7, uint8_t reg, uint8_t *value)
{
    return hal_i2c_read(dev_addr7, reg, value, 1);
}
