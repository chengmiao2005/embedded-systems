/**
 * @file    bsp_sys.h
 * @brief   80 MHz 时钟、1 ms 系统节拍、阻塞延时
 */
#ifndef BSP_SYS_H
#define BSP_SYS_H

#include <stdint.h>

void     System_Init(void);
uint32_t Millis(void);
void     Delay_ms(uint32_t ms);

#endif /* BSP_SYS_H */
