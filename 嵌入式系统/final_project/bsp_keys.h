/**
 * @file    bsp_keys.h
 * @brief   4 个独立按键，20 ms 消抖，短按/长按事件
 */
#ifndef BSP_KEYS_H
#define BSP_KEYS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    KEY_EVT_NONE = 0,
    KEY_EVT_UP,
    KEY_EVT_DOWN,
    KEY_EVT_OK,
    KEY_EVT_BACK,
    KEY_EVT_OK_LONG,
    KEY_EVT_BACK_LONG
} KeyEvent;

void     Keys_Init(void);
void     Keys_Scan(void);          /* 主循环里反复调用，内部 5 ms 节流 */
void     Keys_OnTick(void);        /* RUN 页由 1 ms SysTick 调用，沿用 5 ms 消抖采样 */
void     Keys_SetRunScan(bool enable);
KeyEvent Keys_GetEvent(void);      /* 无事件返回 KEY_EVT_NONE */
bool     Keys_IsDown(uint8_t index); /* 调试用，index: 0=UP 1=DOWN 2=OK 3=BACK */

/**
 * @brief 在电机阻塞动作中轮询“返回键长按”
 *
 * 转盘和送牌延时阻塞前台时，返回键仍保留原来的独立停止检测。
 * 在运动循环里每 1 ms 调用本函数，长按 0.9 s 后返回一次 true，
 * 让 Carousel/Dealer 能立即刹车。
 */
bool     Keys_BackLongHeld(void);

#endif /* BSP_KEYS_H */
