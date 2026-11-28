/*
 * 无线直发梳固件 — 软件 I2C 主机 hal_i2c.h v1.0
 *
 * 引脚：SCL=PA6，SDA=PA5（V5 §2）；上拉 R17/R18 10kΩ 至 +3V3（connections.csv）。
 * 开漏模拟：PA 数据位恒为 0；拉低=SCL/SDA 方向位置 0（输出），释放=方向位置 1
 * （输入，靠上拉电阻拉高）。速率 100kHz（半周期 5µs，见 hal_i2c.c 的延时标定）。
 *
 * 时序依据：TI BQ25713 数据手册 SLUSD83C §9.5.1（标准 I2C：START/STOP 定义、
 * MSB 先行、每字节后 1 位 ACK、支持时钟拉伸）。
 */

#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void hal_i2c_init(void);              /* 总线恢复（SDA 被拉住时补 9 个时钟） */
bool hal_i2c_write(uint8_t dev_addr7, uint8_t reg, const uint8_t *data, uint8_t len);
bool hal_i2c_read(uint8_t dev_addr7, uint8_t reg, uint8_t *data, uint8_t len);
bool hal_i2c_write_byte(uint8_t dev_addr7, uint8_t reg, uint8_t value);
bool hal_i2c_read_byte(uint8_t dev_addr7, uint8_t reg, uint8_t *value);

#ifdef __cplusplus
}
#endif

#endif /* HAL_I2C_H */
