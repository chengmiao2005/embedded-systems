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
