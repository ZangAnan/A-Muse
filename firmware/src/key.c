/*
 * 无线直发梳固件 — 按键消抖 key.c v1.0
 */

#include "key.h"

void key_init(Key *k)
{
    k->stable = 0;
    k->raw_last = 0;
    k->debounce_cnt = 0;
    k->press_ticks = 0;
    k->long_fired = false;
}

KeyEvent key_scan(Key *k, bool raw_pressed)
{
    uint8_t raw = raw_pressed ? 1u : 0u;

    /* 消抖计数：与上次一致则累加，否则清零 */
    if (raw == k->raw_last) {
        if (k->debounce_cnt < 0xFFu) k->debounce_cnt++;
    } else {
        k->debounce_cnt = 0;
        k->raw_last = raw;
    }

    /* 连续 KEY_DEBOUNCE_SAMPLES 次一致且与稳定状态不同 → 状态翻转 */
    if (k->debounce_cnt >= KEY_DEBOUNCE_SAMPLES && raw != k->stable) {
        k->stable = raw;
        if (raw == 1u) {
            k->press_ticks = 0;
            k->long_fired = false;
            return KEY_EV_PRESS;
        }
        /* 松开：未触发过 LONG 且按下不足 1.5s → 短按 */
        if (!k->long_fired && k->press_ticks < KEY_LONG_TICKS) {
            return KEY_EV_SHORT;
        }
        return KEY_EV_RELEASE;
    }

    /* 稳定按下中：计时，到 1.5s 触发一次 LONG */
    if (k->stable == 1u) {
        if (k->press_ticks < 0xFFFFu) k->press_ticks++;
        if (!k->long_fired && k->press_ticks >= KEY_LONG_TICKS) {
            k->long_fired = true;
            return KEY_EV_LONG;
        }
    }
    return KEY_EV_NONE;
}
