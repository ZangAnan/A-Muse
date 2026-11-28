/*
 * 无线直发梳固件 — 按键消抖 key.h v1.0
 *
 * 单按键（PA1，内部上拉，按下=低；V5 §2）。每 5ms 滴答调用一次 key_scan()。
 * 消抖：连续 4 次采样（20ms）一致才算状态变化。
 *
 * 事件（用户确认②/⑥相关）：
 *   KEY_EV_PRESS：消抖后确认按下（休眠唤醒用此事件，响应最快）；
 *   KEY_EV_RELEASE：消抖后确认松开；
 *   KEY_EV_SHORT：按下后 1.5s 内松开（换档用）；
 *   KEY_EV_LONG：持续按下满 1.5s（开机/关机用，1.5s 到达时立即触发一次，
 *     不必等松开）。
 */

#ifndef KEY_H
#define KEY_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEY_DEBOUNCE_SAMPLES 4     /* 连续 4 次一致（20ms） */
#define KEY_LONG_TICKS 300         /* 1.5s = 300 个 5ms tick */

typedef enum {
    KEY_EV_NONE = 0,
    KEY_EV_PRESS,
    KEY_EV_RELEASE,
    KEY_EV_SHORT,
    KEY_EV_LONG
} KeyEvent;

typedef struct {
    uint8_t stable;       /* 0=松开，1=按下（消抖后） */
    uint8_t raw_last;     /* 上次原始采样 */
    uint8_t debounce_cnt; /* 连续一致采样计数 */
    uint16_t press_ticks;  /* 稳定按下已持续的 5ms tick 数 */
    bool long_fired;      /* 本次按下是否已触发过 LONG */
} Key;

void key_init(Key *k);
KeyEvent key_scan(Key *k, bool raw_pressed); /* 每 5ms 调用一次，raw_pressed=true 表示按下 */

#ifdef __cplusplus
}
#endif

#endif /* KEY_H */
