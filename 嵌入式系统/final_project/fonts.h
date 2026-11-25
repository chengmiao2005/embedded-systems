/**
 * @file    fonts.h
 * @brief   位图字模数据（由 tools/gen_fonts.py 自动生成）
 */
#ifndef FONTS_H
#define FONTS_H

#include <stdint.h>

typedef struct
{
    uint16_t cp;            /* Unicode 码位 */
    uint16_t rows[16];      /* 16 行，bit15 = 最左像素 */
} CnGlyph;

extern const CnGlyph  g_cnGlyphs[];
extern const uint16_t g_cnGlyphCount;

/* ASCII 0x20..0x7E，10x16 单元格，bit15 起有效 */
extern const uint16_t g_ascii10x16[95][16];

/* ASCII 0x20..0x7E，6x8 单元格，bit7 起有效 */
extern const uint8_t  g_ascii6x8[95][8];

#endif /* FONTS_H */
