/**
 * @file    main.c
 * @brief   智能发牌机主程序
 *
 * 硬件：EK-TM4C123GXL + ST7735 128x160 + 双路 H 桥 双电机 + 4 按键
 * 工具：CCS 12 + TivaWare driverlib
 */
#include "bsp_sys.h"
#include "bsp_keys.h"
#include "motor.h"
#include "carousel.h"
#include "dealer.h"
#include "ui.h"
#include "gfx.h"
#include "config.h"

static void turn_status(uint16_t y, const char *message)
{
    GFX_FillRect(0, y, LCD_WIDTH, 8, COLOR_BG);
    GFX_TextSmallCentered(y, message, COLOR_TEXT, COLOR_BG);
}

static void turn_test(void)
{
    bool ready = false;
    uint8_t keys, last_keys = 0U;
    KeyEvent event;

    GFX_Init();
    GFX_Clear(COLOR_BG);
    GFX_TextSmallCentered(18, "TURN TEST " FW_VERSION, COLOR_TEXT, COLOR_BG);
    GFX_TextSmallCentered(46, "SW1: -   SW2: +", COLOR_TEXT, COLOR_BG);
    turn_status(74, "RELEASE KEYS");
    GFX_TextSmallCentered(136, "RESET: EXIT", COLOR_TEXT, COLOR_BG);
    for (;;)
    {
        Keys_Scan();
        event = Keys_GetEvent();
        /* 进入测试时按住的 SW1，以及同时按两键，都不触发点动。 */
        keys = (Keys_IsDown(2U) ? 1U : 0U) | (Keys_IsDown(3U) ? 2U : 0U);
        if (ready && keys == 3U)
        {
            ready = false;
            turn_status(74, "RELEASE KEYS");
        }
        if (!ready)
        {
            if (keys == 0U && event == KEY_EVT_NONE)
            {
                ready = true;
                last_keys = 0U;
                turn_status(74, "READY");
            }
            continue;
        }
        if (keys != last_keys)
        {
            turn_status(74, keys == 1U ? "SW1 DOWN" : keys == 2U ? "SW2 DOWN" : "READY");
            last_keys = keys;
        }
        if (event == KEY_EVT_OK_LONG || event == KEY_EVT_BACK_LONG)
        {
            turn_status(74, "SHORT TAP ONLY");
        }
        if (keys != 0U || (event != KEY_EVT_OK && event != KEY_EVT_BACK)) { continue; }

        Carousel_TestJog(event == KEY_EVT_BACK);
        turn_status(102, event == KEY_EVT_OK ? "SW1 SENT" : "SW2 SENT");
    }
}

static void feed_test(void)
{
    bool ready = false;
    KeyEvent event;
    GFX_Init();
    GFX_Clear(COLOR_BG);
    GFX_TextSmallCentered(35, "FEED TEST", COLOR_TEXT, COLOR_BG);
    GFX_TextSmallCentered(65, "SW1: PULSE 300 ms", COLOR_TEXT, COLOR_BG);
    GFX_TextSmallCentered(85, "RESET: EXIT", COLOR_TEXT, COLOR_BG);
    for (;;)
    {
        Keys_Scan();
        event = Keys_GetEvent();
        if (ready && event == KEY_EVT_OK)
        {
            Motor_Run(MOTOR_FEED, 100);
            Delay_ms(300U);
            Motor_Stop(MOTOR_FEED);
        }
        if (!Keys_IsDown(2U) && !Keys_IsDown(3U)) { ready = true; }
    }
}

int main(void)
{
    System_Init();          /* 80 MHz + 1 ms SysTick */
    Keys_Init();
    Motor_Init();
    if (Keys_IsDown(2U)) { turn_test(); }
    if (Keys_IsDown(3U)) { feed_test(); }
    Carousel_Init();
    Dealer_Init();
    UI_Init();              /* 屏幕初始化 + 开机画面 + 主菜单 */

    for (;;)
    {
        Keys_Scan();
        UI_Task(Keys_GetEvent());
        Dealer_Task();      /* 阻塞式完成一次“转动/发牌”动作 */
    }
}
