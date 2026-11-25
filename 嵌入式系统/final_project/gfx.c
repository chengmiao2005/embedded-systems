/**
 * @file    gfx.c
 * @brief   基础图形与中英文混合文字
 */
#include "gfx.h"
#include "fonts.h"
#include "st7735.h"

const uint16_t COLOR_BG      = 0x0884;   /* #0B1020 深海军蓝 */
const uint16_t COLOR_PANEL   = 0x10E6;   /* #151C32 */
const uint16_t COLOR_PANEL2  = 0x1949;   /* #1B2442 */
const uint16_t COLOR_LINE    = 0x29AA;   /* #2A3550 */
const uint16_t COLOR_TEXT    = 0xEEBB;   /* #E8E8E8 */
const uint16_t COLOR_MUTED   = 0x9517;   /* #94A3B8 */
const uint16_t COLOR_ACCENT  = 0x269D;   /* #22D3EE 青 */
const uint16_t COLOR_GOLD    = 0xFDE4;   /* #FBBF24 */
const uint16_t COLOR_GREEN   = 0x3693;   /* #34D399 */
const uint16_t COLOR_RED     = 0xFB8E;   /* #F87171 */
const uint16_t COLOR_WHITE   = 0xFFFF;
const uint16_t COLOR_DARK    = 0x0841;   /* 按钮上的深色字 */

static uint16_t min_u16(uint16_t a, uint16_t b)
{
    return (a < b) ? a : b;
}

void GFX_Init(void)
{
    ST7735_Init();
    ST7735_Backlight(true);
}

void GFX_Clear(uint16_t color)
{
    ST7735_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void GFX_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    ST7735_FillRect(x, y, w, h, color);
}

void GFX_HLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color)
{
    ST7735_FillRect(x, y, w, 1, color);
}

void GFX_VLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color)
{
    ST7735_FillRect(x, y, 1, h, color);
}

void GFX_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((w == 0U) || (h == 0U))
    {
        return;
    }
    GFX_HLine(x, y, w, color);
    GFX_HLine(x, (uint16_t)(y + h - 1U), w, color);
    GFX_VLine(x, y, h, color);
    GFX_VLine((uint16_t)(x + w - 1U), y, h, color);
}

void GFX_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx = (x1 > x0) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t dy = (y1 > y0) ? (int16_t)(y0 - y1) : (int16_t)(y1 - y0);
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = (int16_t)(dx + dy);

    for (;;)
    {
        if ((x0 >= 0) && (x0 < (int16_t)LCD_WIDTH) &&
            (y0 >= 0) && (y0 < (int16_t)LCD_HEIGHT))
        {
            ST7735_DrawPixel((uint16_t)x0, (uint16_t)y0, color);
        }
        if ((x0 == x1) && (y0 == y1))
        {
            break;
        }
        {
            int16_t e2 = (int16_t)(2 * err);
            if (e2 >= dy)
            {
                err = (int16_t)(err + dy);
                x0 = (int16_t)(x0 + sx);
            }
            if (e2 <= dx)
            {
                err = (int16_t)(err + dx);
                y0 = (int16_t)(y0 + sy);
            }
        }
    }
}

void GFX_FillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    int16_t dy;

    for (dy = -r; dy <= r; dy++)
    {
        int16_t y = (int16_t)(cy + dy);
        int16_t dx;

        if ((y < 0) || (y >= (int16_t)LCD_HEIGHT))
        {
            continue;
        }
        /* dx = floor(sqrt(r^2 - dy^2))，用整数循环避免浮点 */
        dx = 0;
        while (((int32_t)(dx + 1) * (dx + 1) + (int32_t)dy * dy) <= (int32_t)r * r)
        {
            dx++;
        }
        if (dx >= 0)
        {
            int16_t x = (int16_t)(cx - dx);
            int16_t w = (int16_t)(2 * dx + 1);
            if (x < 0)
            {
                w = (int16_t)(w + x);
                x = 0;
            }
            if ((x + w) > (int16_t)LCD_WIDTH)
            {
                w = (int16_t)((int16_t)LCD_WIDTH - x);
            }
            if (w > 0)
            {
                ST7735_FillRect((uint16_t)x, (uint16_t)y,
                                (uint16_t)w, 1, color);
            }
        }
    }
}

void GFX_DrawCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    int16_t x = r;
    int16_t y = 0;
    int16_t err = (int16_t)(1 - r);

    while (x >= y)
    {
        int16_t pts[8][2] =
        {
            { (int16_t)(cx + x), (int16_t)(cy + y) },
            { (int16_t)(cx + y), (int16_t)(cy + x) },
            { (int16_t)(cx - y), (int16_t)(cy + x) },
            { (int16_t)(cx - x), (int16_t)(cy + y) },
            { (int16_t)(cx - x), (int16_t)(cy - y) },
            { (int16_t)(cx - y), (int16_t)(cy - x) },
            { (int16_t)(cx + y), (int16_t)(cy - x) },
            { (int16_t)(cx + x), (int16_t)(cy - y) }
        };
        uint8_t i;

        for (i = 0U; i < 8U; i++)
        {
            if ((pts[i][0] >= 0) && (pts[i][0] < (int16_t)LCD_WIDTH) &&
                (pts[i][1] >= 0) && (pts[i][1] < (int16_t)LCD_HEIGHT))
            {
                ST7735_DrawPixel((uint16_t)pts[i][0], (uint16_t)pts[i][1], color);
            }
        }

        y++;
        if (err < 0)
        {
            err = (int16_t)(err + 2 * y + 1);
        }
        else
        {
            x--;
            err = (int16_t)(err + 2 * (y - x) + 1);
        }
    }
}

/* --------------------------------------------------------------------------
 * 文字
 * -------------------------------------------------------------------------- */

static const CnGlyph *cn_find(uint16_t cp)
{
    uint16_t lo = 0U;
    uint16_t hi = (uint16_t)(g_cnGlyphCount - 1U);

    while (lo <= hi)
    {
        uint16_t mid = (uint16_t)((lo + hi) / 2U);
        if (g_cnGlyphs[mid].cp == cp)
        {
            return &g_cnGlyphs[mid];
        }
        if (g_cnGlyphs[mid].cp < cp)
        {
            lo = (uint16_t)(mid + 1U);
        }
        else
        {
            if (mid == 0U)
            {
                break;
            }
            hi = (uint16_t)(mid - 1U);
        }
    }
    return 0;
}

static uint16_t utf8_next(const char **ps)
{
    const uint8_t *s = (const uint8_t *)*ps;
    uint16_t cp;

    if (s[0] < 0x80U)
    {
        *ps += 1;
        return (uint16_t)s[0];
    }
    if ((s[0] & 0xE0U) == 0xC0U)
    {
        cp = (uint16_t)(((uint16_t)(s[0] & 0x1FU) << 6) |
                        (uint16_t)(s[1] & 0x3FU));
        *ps += 2;
        return cp;
    }
    if ((s[0] & 0xF0U) == 0xE0U)
    {
        cp = (uint16_t)(((uint16_t)(s[0] & 0x0FU) << 12) |
                        ((uint16_t)(s[1] & 0x3FU) << 6) |
                        (uint16_t)(s[2] & 0x3FU));
        *ps += 3;
        return cp;
    }

    *ps += 1;
    return (uint16_t)'?';
}

static void draw_bitmap(uint16_t x, uint16_t y,
                        const uint16_t *rows, uint16_t w, uint16_t h,
                        uint16_t fg, uint16_t bg)
{
    uint16_t cols;
    uint16_t lines;
    uint16_t c;
    uint16_t r;

    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT) || (w == 0U) || (h == 0U))
    {
        return;
    }

    cols = min_u16(w, (uint16_t)(LCD_WIDTH - x));
    lines = min_u16(h, (uint16_t)(LCD_HEIGHT - y));

    ST7735_SetWindow(x, y, (uint16_t)(x + cols - 1U), (uint16_t)(y + lines - 1U));
    for (r = 0U; r < lines; r++)
    {
        uint16_t bits = rows[r];
        for (c = 0U; c < cols; c++)
        {
            ST7735_PushColor((bits & (uint16_t)(0x8000U >> c)) ? fg : bg);
        }
    }
    ST7735_EndWindow();
}

static void draw_missing(uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
    uint16_t r;
    uint16_t box[16];

    for (r = 0U; r < 16U; r++)
    {
        box[r] = 0x7FFE;       /* 空框 */
    }
    box[0] = 0xFFFF;
    box[15] = 0xFFFF;
    draw_bitmap(x, y, box, 16U, 16U, fg, bg);
}

void GFX_Text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t cx = x;

    while (*s)
    {
        uint16_t cp = utf8_next(&s);
        if (cp < 0x80U)
        {
            if ((cp >= 0x20U) && (cp <= 0x7EU))
            {
                draw_bitmap(cx, y, g_ascii10x16[cp - 0x20U], 10U, 16U, fg, bg);
            }
            cx = (uint16_t)(cx + 10U);
        }
        else
        {
            const CnGlyph *g = cn_find(cp);
            if (g != 0)
            {
                draw_bitmap(cx, y, g->rows, 16U, 16U, fg, bg);
            }
            else
            {
                draw_missing(cx, y, fg, bg);
            }
            cx = (uint16_t)(cx + 16U);
        }
    }
}

void GFX_TextCentered(uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t w = GFX_TextWidth(s);
    uint16_t x = (w < LCD_WIDTH) ? (uint16_t)((LCD_WIDTH - w) / 2U) : 0U;
    GFX_Text(x, y, s, fg, bg);
}

uint16_t GFX_TextWidth(const char *s)
{
    uint16_t w = 0U;

    while (*s)
    {
        uint16_t cp = utf8_next(&s);
        w = (uint16_t)(w + ((cp < 0x80U) ? 10U : 16U));
    }
    return w;
}

uint16_t GFX_TextHeight(const char *s)
{
    (void)s;
    return 16U;
}

void GFX_TextSmall(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t cx = x;

    while (*s)
    {
        uint8_t ch = (uint8_t)*s++;
        uint16_t cols;
        uint16_t lines;
        uint16_t r;
        uint16_t c;

        if ((ch < 0x20U) || (ch > 0x7EU))
        {
            ch = (uint8_t)'?';
        }
        if ((cx >= LCD_WIDTH) || (y >= LCD_HEIGHT))
        {
            return;
        }

        cols = min_u16(6U, (uint16_t)(LCD_WIDTH - cx));
        lines = min_u16(8U, (uint16_t)(LCD_HEIGHT - y));

        ST7735_SetWindow(cx, y,
                         (uint16_t)(cx + cols - 1U),
                         (uint16_t)(y + lines - 1U));
        for (r = 0U; r < lines; r++)
        {
            uint8_t bits = g_ascii6x8[ch - 0x20U][r];
            for (c = 0U; c < cols; c++)
            {
                ST7735_PushColor((bits & (uint8_t)(0x80U >> c)) ? fg : bg);
            }
        }
        ST7735_EndWindow();
        cx = (uint16_t)(cx + 6U);
    }
}

void GFX_TextSmallCentered(uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t w = GFX_TextSmallWidth(s);
    uint16_t x = (w < LCD_WIDTH) ? (uint16_t)((LCD_WIDTH - w) / 2U) : 0U;
    GFX_TextSmall(x, y, s, fg, bg);
}

uint16_t GFX_TextSmallWidth(const char *s)
{
    uint16_t n = 0U;
    while (*s++)
    {
        n++;
    }
    return (uint16_t)(n * 6U);
}

void GFX_BigNumber(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t n = 0U;
    uint16_t row;
    uint16_t col;
    uint16_t total_w;

    while (s[n])
    {
        n++;
    }
    if (n == 0U)
    {
        return;
    }
    total_w = (uint16_t)(n * 20U);
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    {
        uint16_t cols = min_u16(total_w, (uint16_t)(LCD_WIDTH - x));
        uint16_t lines = min_u16(32U, (uint16_t)(LCD_HEIGHT - y));

        ST7735_SetWindow(x, y, (uint16_t)(x + cols - 1U), (uint16_t)(y + lines - 1U));
        for (row = 0U; row < lines; row++)
        {
            uint16_t src_row = (uint16_t)(row / 2U);
            for (col = 0U; col < cols; col++)
            {
                uint16_t ch_idx = (uint16_t)(col / 20U);
                uint16_t ch_col = (uint16_t)((col % 20U) / 2U);
                uint8_t  ch = (uint8_t)s[ch_idx];
                uint16_t bits = 0U;

                if ((ch >= 0x20U) && (ch <= 0x7EU))
                {
                    bits = g_ascii10x16[ch - 0x20U][src_row];
                }
                ST7735_PushColor((bits & (uint16_t)(0x8000U >> ch_col)) ? fg : bg);
            }
        }
        ST7735_EndWindow();
    }
}

uint16_t GFX_BigNumberWidth(const char *s)
{
    uint16_t n = 0U;
    while (*s++)
    {
        n++;
    }
    return (uint16_t)(n * 20U);
}
