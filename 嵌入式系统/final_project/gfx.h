/**
 * @file    gfx.h
 * @brief   基础图形与中英文混合文字
 */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>

#include "config.h"

extern const uint16_t COLOR_BG;
extern const uint16_t COLOR_PANEL;
extern const uint16_t COLOR_PANEL2;
extern const uint16_t COLOR_LINE;
extern const uint16_t COLOR_TEXT;
extern const uint16_t COLOR_MUTED;
extern const uint16_t COLOR_ACCENT;
extern const uint16_t COLOR_GOLD;
extern const uint16_t COLOR_GREEN;
extern const uint16_t COLOR_RED;
extern const uint16_t COLOR_WHITE;
extern const uint16_t COLOR_DARK;

void GFX_Init(void);
void GFX_Clear(uint16_t color);
void GFX_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void GFX_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void GFX_HLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void GFX_VLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void GFX_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void GFX_FillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color);
void GFX_DrawCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color);

/* 中文 16x16 + ASCII 10x16 混排 */
void     GFX_Text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);
void     GFX_TextCentered(uint16_t y, const char *s, uint16_t fg, uint16_t bg);
uint16_t GFX_TextWidth(const char *s);
uint16_t GFX_TextHeight(const char *s);

/* 小号 ASCII 6x8，用于底部提示 */
void     GFX_TextSmall(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);
void     GFX_TextSmallCentered(uint16_t y, const char *s, uint16_t fg, uint16_t bg);
uint16_t GFX_TextSmallWidth(const char *s);

/* 大号数字（ASCII 放大 2 倍，20x32/字符） */
void     GFX_BigNumber(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);
uint16_t GFX_BigNumberWidth(const char *s);

#endif /* GFX_H */
