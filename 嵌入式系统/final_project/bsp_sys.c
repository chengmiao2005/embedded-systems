/**
 * @file    bsp_sys.c
 * @brief   系统时钟与毫秒节拍
 */
#include "bsp_sys.h"
#include "bsp_keys.h"
#include "config.h"

#include "inc/hw_memmap.h"
#include "driverlib/interrupt.h"
#include "driverlib/sysctl.h"
#include "driverlib/systick.h"

static volatile uint32_t s_millis = 0U;

/* SysTick 中断：1 kHz。CCS 启动向量直接指向此函数。 */
void SysTick_Handler(void)
{
    s_millis++;
    Keys_OnTick();
}

void System_Init(void)
{
    /* 16 MHz 晶振 -> PLL -> 80 MHz */
    SysCtlClockSet(SYSCTL_SYSDIV_2_5 | SYSCTL_USE_PLL |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    SysTickPeriodSet(SysCtlClockGet() / 1000U);
    SysTickEnable();
    SysTickIntEnable();
    IntMasterEnable();
}

uint32_t Millis(void)
{
    return s_millis;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = s_millis;
    while ((s_millis - start) < ms) {
        /* 空等；SysTick 会继续走 */
    }
}
