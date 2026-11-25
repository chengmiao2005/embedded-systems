/**
 * @file    st7735.h
 * @brief   ST7735 128x160 SPI TFT 底层驱动（SSI0，阻塞式）
 */
#ifndef ST7735_H
#define ST7735_H

#include <stdint.h>
#include <stdbool.h>

void ST7735_Init(void);
void ST7735_Backlight(bool on);

void ST7735_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ST7735_PushColor(uint16_t color);
void ST7735_EndWindow(void);
void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color);

#endif /* ST7735_H */
