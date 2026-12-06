/**
 * @file    ui.c
 * @brief   128x160 中文界面、模式选择、参数设置、运行/暂停/完成/错误页面
 */
#include "ui.h"

#include <string.h>

#include "config.h"
#include "bsp_sys.h"
#include "carousel.h"
#include "dealer.h"
#include "gfx.h"
#include "motor.h"

typedef enum
{
    SCR_MENU = 0,
    SCR_CONFIG,
    SCR_RUN,
    SCR_PAUSED,
    SCR_DONE,
    SCR_ERROR,
    SCR_ALIGN,
    SCR_RETURN_TRIM
} UiScreen;

static UiScreen s_screen;
static uint8_t  s_menu_sel;
static DealMode s_mode;
static bool s_align_ready;
static int16_t s_trim_edit_ms;

/* 每种模式独立保存参数 */
static uint8_t s_cfg_players[DEAL_MODE_COUNT];
static uint8_t s_cfg_per[DEAL_MODE_COUNT];

static uint8_t s_row;          /* 当前配置行；最后一行是“开始发牌” */
static bool    s_edit;         /* 是否正在编辑数值 */
static DealerError s_error;
static uint16_t s_start_total;

static uint32_t s_last_dyn_ms;
static uint16_t s_cache_dealt;
static uint16_t s_cache_rem;
static uint8_t  s_cache_round;
static uint8_t  s_cache_station;
static uint8_t  s_cache_player;
static uint8_t  s_cache_phase;

static const char *mode_name(DealMode mode)
{
    if (mode == DEAL_MODE_TEXAS)  { return "德州扑克"; }
    if (mode == DEAL_MODE_CUSTOM) { return "自定义"; }
    if (mode == DEAL_MODE_SEQUENCE_TEST) { return "3张发牌"; }
    return "斗地主";
}

static uint8_t value_rows(DealMode mode)
{
    if (mode == DEAL_MODE_TEXAS)  { return 1U; }
    if (mode == DEAL_MODE_CUSTOM) { return 2U; }
    return 0U;
}

static void u16_to_str(uint16_t v, char *buf)
{
    char tmp[6];
    uint8_t n = 0U;

    if (v == 0U)
    {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    while ((v > 0U) && (n < 5U))
    {
        tmp[n] = (char)('0' + (v % 10U));
        v = (uint16_t)(v / 10U);
        n++;
    }
    while (n > 0U)
    {
        n--;
        *buf++ = tmp[n];
    }
    *buf = '\0';
}

static void format_total(char *buf, uint16_t total)
{
    char num[6];

    u16_to_str(total, num);
    strcpy(buf, "共");
    strcat(buf, num);
    strcat(buf, "张");
}

static void format_remaining(char *buf, uint16_t total, uint16_t dealt)
{
    char num[6];
    uint16_t rem = (dealt < total) ? (uint16_t)(total - dealt) : 0U;

    u16_to_str(rem, num);
    strcpy(buf, "剩余 ");
    strcat(buf, num);
    strcat(buf, " 张");
}

static void format_round(char *buf, const DealerStatus *st)
{
    char num[6];

    if (st->mode == DEAL_MODE_SEQUENCE_TEST)
    {
        static const char *const targets[] = { "1 CENTER", "2 LEFT", "3 RIGHT" };
        strcpy(buf, targets[st->player]);
        return;
    }
    if (st->station == STATION_PLAYER)
    {
        uint8_t r = (st->round == 0U) ? 1U : st->round;

        strcpy(buf, "第");
        u16_to_str((uint16_t)r, num);
        strcat(buf, num);
        strcat(buf, "/");
        u16_to_str((uint16_t)st->rounds, num);
        strcat(buf, num);
        strcat(buf, "轮 P");
        u16_to_str((uint16_t)(st->player + 1U), num);
        strcat(buf, num);
    }
    else if (st->station == STATION_COMMUNITY)
    {
        if (st->mode == DEAL_MODE_DDZ)
        {
            strcpy(buf, "发底牌");
        }
        else
        {
            strcpy(buf, "发公共牌");
        }
    }
    else
    {
        strcpy(buf, "烧牌");
    }
}

static void draw_header(const char *title, const char *tag)
{
    GFX_Text(8, 3, title, COLOR_TEXT, COLOR_BG);
    if (tag != 0)
    {
        GFX_TextSmall(96, 9, tag, COLOR_MUTED, COLOR_BG);
    }
    GFX_FillRect(0, 22, LCD_WIDTH, 2, COLOR_ACCENT);
}

static void draw_footer(const char *s)
{
    GFX_TextSmallCentered(150, s, COLOR_MUTED, COLOR_BG);
}

static void draw_menu(void)
{
    uint8_t i;

    GFX_Clear(COLOR_BG);
    draw_header("自动发牌机", 0);
    GFX_TextSmall(98, 9, FW_VERSION, COLOR_LINE, COLOR_BG);

    for (i = 0U; i < DEAL_MODE_COUNT; i++)
    {
        uint16_t y = (uint16_t)(26U + (uint16_t)i * 27U);
        bool sel = (i == s_menu_sel);
        const char *name = mode_name((DealMode)i);

        if (sel)
        {
            GFX_FillRect(6, y, 116, 26, COLOR_PANEL);
            GFX_FillRect(6, y, 4, 26, COLOR_ACCENT);
        }

        GFX_Text(20, (uint16_t)(y + 6U), name,
                 sel ? COLOR_TEXT : COLOR_MUTED, sel ? COLOR_PANEL : COLOR_BG);

        {
            char idx[3];
            idx[0] = (char)('0' + (i + 1U) / 10U);
            idx[1] = (char)('0' + (i + 1U) % 10U);
            idx[2] = '\0';
            GFX_TextSmall(94, (uint16_t)(y + 10U), idx,
                          sel ? COLOR_ACCENT : COLOR_LINE,
                          sel ? COLOR_PANEL : COLOR_BG);
        }

        if (sel)
        {
            GFX_Text(112, (uint16_t)(y + 6U), ">", COLOR_ACCENT, COLOR_PANEL);
        }
    }

    GFX_TextSmallCentered(137, "UP/DN: MODE  SW1: OK", COLOR_MUTED, COLOR_BG);
    draw_footer("HOLD SW1: RETURN TRIM");
}

static void draw_trim_value(void)
{
    char value[12];
    value[0] = (s_trim_edit_ms < 0) ? '-' : '+';
    u16_to_str((uint16_t)((s_trim_edit_ms < 0) ? -s_trim_edit_ms : s_trim_edit_ms), value + 1);
    strcat(value, " ms");
    GFX_FillRect(0, 50, LCD_WIDTH, 20, COLOR_BG);
    GFX_TextCentered(52, value, COLOR_GOLD, COLOR_BG);
}

static void enter_return_trim(void)
{
    s_screen = SCR_RETURN_TRIM;
    s_trim_edit_ms = Carousel_GetReturnTrim();
    GFX_Clear(COLOR_BG);
    draw_header("回中", "TRIM");
    GFX_TextSmallCentered(33, "RIGHT TO CENTER ONLY", COLOR_TEXT, COLOR_BG);
    draw_trim_value();
    GFX_TextSmallCentered(83, "UP: MORE LEFT", COLOR_TEXT, COLOR_BG);
    GFX_TextSmallCentered(99, "DOWN: MORE RIGHT", COLOR_TEXT, COLOR_BG);
    draw_footer("SW1:APPLY  SW2:CANCEL");
}

static void enter_menu(void)
{
    if (!Carousel_IsHomed())
    {
        Motor_Stop(MOTOR_CAROUSEL);
        Motor_Stop(MOTOR_FEED);
        s_screen = SCR_ALIGN;
        s_align_ready = false;
        GFX_Clear(COLOR_BG);
        draw_header("确定中位", FW_VERSION);
        GFX_TextCentered(38, "请回中位", COLOR_GOLD, COLOR_BG);
        GFX_TextSmallCentered(72, "Align outlet by hand", COLOR_TEXT, COLOR_BG);
        GFX_TextSmallCentered(88, "with center mark.", COLOR_TEXT, COLOR_BG);
        GFX_TextCentered(112, "按SW1确定", COLOR_ACCENT, COLOR_BG);
        draw_footer("SW1: CONFIRM CENTER");
        return;
    }
    s_screen = SCR_MENU;
    draw_menu();
}

static void draw_value_row(uint16_t y, const char *label, const char *value,
                           bool selected, bool editing)
{
    uint16_t w = GFX_TextWidth(value);
    uint16_t vx = (uint16_t)(114U - w);

    if (selected)
    {
        GFX_FillRect(8, y, 112, 24, COLOR_PANEL);
        GFX_FillRect(8, y, 3, 24, COLOR_ACCENT);
    }
    if (editing)
    {
        GFX_FillRect(84, (uint16_t)(y + 2U), 36, 20, COLOR_PANEL2);
        vx = (uint16_t)(114U - w);
    }

    GFX_Text(16, (uint16_t)(y + 4U), label,
             selected ? COLOR_TEXT : COLOR_MUTED,
             selected ? COLOR_PANEL : COLOR_BG);

    GFX_Text(vx, (uint16_t)(y + 4U), value,
             editing ? COLOR_GOLD : (selected ? COLOR_ACCENT : COLOR_TEXT),
             editing ? COLOR_PANEL2 : (selected ? COLOR_PANEL : COLOR_BG));

    if (editing)
    {
        GFX_HLine(82, (uint16_t)(y + 21U), 38, COLOR_GOLD);
    }
}

static void draw_start_button(uint16_t y, bool selected)
{
    if (selected)
    {
        GFX_FillRect(10, y, 108, 24, COLOR_ACCENT);
    }
    else
    {
        GFX_FillRect(10, y, 108, 24, COLOR_PANEL);
        GFX_DrawRect(10, y, 108, 24, COLOR_LINE);
    }

    GFX_TextCentered((uint16_t)(y + 4U), "开始发牌",
                     selected ? COLOR_DARK : COLOR_ACCENT,
                     selected ? COLOR_ACCENT : COLOR_PANEL);
}

static void draw_config(void)
{
    uint8_t rows = value_rows(s_mode);
    char num[6];
    char line[24];
    uint16_t total;
    uint8_t players;
    uint8_t per;
    uint16_t y;

    GFX_Clear(COLOR_BG);
    draw_header(mode_name(s_mode), "SETUP");

    players = s_cfg_players[s_mode];
    per = s_cfg_per[s_mode];
    total = Dealer_CalcTotal(s_mode, players, per);

    if (s_mode == DEAL_MODE_SEQUENCE_TEST)
    {
        GFX_TextSmallCentered(35, "ALIGN OUTLET TO ZERO", COLOR_GOLD, COLOR_BG);
        GFX_TextSmallCentered(51, "1  CENTER: DEAL", COLOR_TEXT, COLOR_BG);
        GFX_TextSmallCentered(67, "2  LEFT: DEAL", COLOR_TEXT, COLOR_BG);
        GFX_TextSmallCentered(83, "SWEEP LEFT TO RIGHT", COLOR_GOLD, COLOR_BG);
        GFX_TextSmallCentered(99, "3  RIGHT: DEAL", COLOR_TEXT, COLOR_BG);
        draw_start_button(120, true);
    }
    else if (s_mode == DEAL_MODE_DDZ)
    {
        GFX_TextCentered(36, "固定规则", COLOR_MUTED, COLOR_BG);
        GFX_TextCentered(58, "3人17张", COLOR_TEXT, COLOR_BG);
        GFX_TextCentered(80, "底牌3张", COLOR_TEXT, COLOR_BG);
        format_total(line, total);
        GFX_TextCentered(102, line, COLOR_ACCENT, COLOR_BG);
        draw_start_button(120, (s_row == 0U));
    }
    else
    {
        y = 44;
        u16_to_str((uint16_t)players, num);
        draw_value_row(y, "人数", num, (s_row == 0U),
                       (s_row == 0U) && s_edit);

        if (s_mode == DEAL_MODE_CUSTOM)
        {
            y = (uint16_t)(y + 28U);
            u16_to_str((uint16_t)per, num);
            draw_value_row(y, "每人张数", num, (s_row == 1U),
                           (s_row == 1U) && s_edit);
            format_total(line, total);
            GFX_TextCentered(100, line, COLOR_ACCENT, COLOR_BG);
        }
        else
        {
            GFX_TextCentered(78, "每人2张", COLOR_TEXT, COLOR_BG);
            format_total(line, total);
            GFX_TextCentered(100, line, COLOR_ACCENT, COLOR_BG);
        }

        draw_start_button(120, (s_row == rows));
    }

    if (s_edit)
    {
        draw_footer("UP/DN  OK SET  BACK");
    }
    else
    {
        draw_footer("UP/DN  OK  BACK");
    }
}

static void draw_bar(uint16_t dealt, uint16_t total, bool complete)
{
    uint16_t w = 0U;

    GFX_FillRect(12, 80, 104, 8, COLOR_LINE);
    if (total > 0U)
    {
        w = (uint16_t)(((uint32_t)dealt * 104U) / total);
        if (w > 104U)
        {
            w = 104U;
        }
    }
    if (w > 0U)
    {
        GFX_FillRect(12, 80, w, 8, complete ? COLOR_GREEN : COLOR_ACCENT);
    }
}

static const char *phase_text(DealerPhase phase)
{
    switch (phase)
    {
    case DEAL_MOVE:    return "转动中";
    case DEAL_SETTLE:  return "定位中";
    case DEAL_FEED:
    case DEAL_RETRACT: return "发牌中";
    case DEAL_PARK:    return "回位中";
    case DEAL_PAUSED:  return "暂停中";
    case DEAL_DONE:    return "完成";
    case DEAL_ERROR:   return "错误";
    default:           return "待机";
    }
}

static uint16_t phase_color(DealerPhase phase)
{
    if ((phase == DEAL_FEED) || (phase == DEAL_RETRACT)) { return COLOR_GREEN; }
    if (phase == DEAL_PAUSED)  { return COLOR_GOLD; }
    if (phase == DEAL_ERROR)   { return COLOR_RED; }
    if (phase == DEAL_DONE)    { return COLOR_GREEN; }
    return COLOR_ACCENT;
}

static void draw_run_status(const DealerStatus *st)
{
    GFX_TextCentered(132, phase_text(st->phase), phase_color(st->phase), COLOR_BG);
}

static void draw_run_static(void)
{
    DealerStatus st;
    char line[24];
    char num[6];

    Dealer_GetStatus(&st);
    GFX_Clear(COLOR_BG);
    draw_header(mode_name(s_mode), "RUN");

    GFX_Text(10, 28, "已发", COLOR_TEXT, COLOR_BG);

    u16_to_str(st.dealt_cards, num);
    GFX_BigNumber((uint16_t)((LCD_WIDTH - GFX_BigNumberWidth(num)) / 2U + 6U),
                  24, num, COLOR_ACCENT, COLOR_BG);

    format_total(line, st.total_cards);
    GFX_TextCentered(60, line, COLOR_MUTED, COLOR_BG);

    draw_bar(st.dealt_cards, st.total_cards, false);

    format_round(line, &st);
    GFX_TextCentered(96, line, COLOR_TEXT, COLOR_BG);

    format_remaining(line, st.total_cards, st.dealt_cards);
    GFX_TextCentered(114, line, COLOR_TEXT, COLOR_BG);

    draw_run_status(&st);
    draw_footer("OK:PAUSE  BACK:HOLD");

    s_cache_dealt = 0xFFFFU;
    s_cache_rem = 0xFFFFU;
    s_cache_round = 0xFFU;
    s_cache_station = 0xFFU;
    s_cache_player = 0xFFU;
    s_cache_phase = 0xFFU;
    s_last_dyn_ms = Millis() - 200U;
    (void)s_start_total;
}

static void draw_run_dynamic(void)
{
    DealerStatus st;
    char line[24];
    char num[6];
    uint16_t rem;

    Dealer_GetStatus(&st);
    rem = (st.dealt_cards < st.total_cards) ?
          (uint16_t)(st.total_cards - st.dealt_cards) : 0U;

    if (st.dealt_cards != s_cache_dealt)
    {
        GFX_FillRect(44, 22, 80, 36, COLOR_BG);
        u16_to_str(st.dealt_cards, num);
        GFX_BigNumber((uint16_t)((LCD_WIDTH - GFX_BigNumberWidth(num)) / 2U + 6U),
                      24, num, COLOR_ACCENT, COLOR_BG);
        draw_bar(st.dealt_cards, st.total_cards, false);
        s_cache_dealt = st.dealt_cards;
    }

    if (rem != s_cache_rem)
    {
        GFX_FillRect(0, 112, LCD_WIDTH, 18, COLOR_BG);
        format_remaining(line, st.total_cards, st.dealt_cards);
        GFX_TextCentered(114, line, COLOR_TEXT, COLOR_BG);
        s_cache_rem = rem;
    }

    if ((st.round != s_cache_round) || (st.station != s_cache_station) ||
        (st.player != s_cache_player))
    {
        GFX_FillRect(0, 94, LCD_WIDTH, 18, COLOR_BG);
        format_round(line, &st);
        GFX_TextCentered(96, line, COLOR_TEXT, COLOR_BG);
        s_cache_round = st.round;
        s_cache_station = st.station;
        s_cache_player = st.player;
    }

    if (st.phase != s_cache_phase)
    {
        draw_bar(st.dealt_cards, st.total_cards, false);
        GFX_FillRect(0, 130, LCD_WIDTH, 18, COLOR_BG);
        draw_run_status(&st);
        s_cache_phase = st.phase;
    }
}

static void draw_paused(void)
{
    DealerStatus st;

    Dealer_GetStatus(&st);
    GFX_Clear(COLOR_BG);
    draw_header(mode_name(s_mode), "PAUSE");

    GFX_FillRect(52, 46, 8, 32, COLOR_GOLD);
    GFX_FillRect(68, 46, 8, 32, COLOR_GOLD);

    GFX_TextCentered(88, "已暂停", COLOR_TEXT, COLOR_BG);
    GFX_TextCentered(110, "确定继续", COLOR_TEXT, COLOR_BG);
    GFX_TextCentered(130, "长按返回停止", COLOR_MUTED, COLOR_BG);

    draw_footer("OK RESUME  BACK STOP");
    (void)st;
}

static void draw_done(void)
{
    DealerStatus st;
    char line[24];

    Dealer_GetStatus(&st);
    GFX_Clear(COLOR_BG);
    draw_header("完成", "DONE");

    GFX_FillCircle(64, 52, 22, COLOR_GREEN);
    GFX_DrawLine(54, 52, 61, 59, COLOR_WHITE);
    GFX_DrawLine(55, 52, 62, 59, COLOR_WHITE);
    GFX_DrawLine(61, 59, 75, 44, COLOR_WHITE);
    GFX_DrawLine(62, 59, 76, 44, COLOR_WHITE);

    GFX_TextCentered(84, "发牌完成", COLOR_TEXT, COLOR_BG);
    format_total(line, (s_start_total > 0U) ? s_start_total : st.total_cards);
    GFX_TextCentered(108, line, COLOR_ACCENT, COLOR_BG);

    draw_footer(s_mode == DEAL_MODE_SEQUENCE_TEST ? "OK/BACK: ALIGN" : "OK:AGAIN  BACK:MENU");
}

static const char *error_title(DealerError err)
{
    switch (err)
    {
    case DEAL_ERR_HOME:
    case DEAL_ERR_MOVE:  return "电机超时";
    case DEAL_ERR_FEED:  return "发牌超时";
    case DEAL_ERR_DECK:  return "牌不够";
    case DEAL_ERR_PARAM: return "参数错误";
    default:             return "已停止";
    }
}

static const char *error_detail(DealerError err)
{
    switch (err)
    {
    case DEAL_ERR_HOME:  return "请回中位";
    case DEAL_ERR_MOVE:  return "请检查电机";
    case DEAL_ERR_FEED:  return "请检查牌堆";
    case DEAL_ERR_DECK:  return "请检查牌堆";
    case DEAL_ERR_PARAM: return "请重新设置";
    default:             return "";
    }
}

static void draw_error(DealerError err)
{
    GFX_Clear(COLOR_BG);
    draw_header("错误", "ERROR");

    GFX_DrawCircle(64, 50, 20, COLOR_RED);
    GFX_FillRect(61, 38, 6, 18, COLOR_WHITE);
    GFX_FillRect(61, 60, 6, 6, COLOR_WHITE);

    GFX_TextCentered(82, error_title(err), COLOR_TEXT, COLOR_BG);
    if (error_detail(err)[0] != '\0')
    {
        GFX_TextCentered(106, error_detail(err), COLOR_MUTED, COLOR_BG);
    }
    draw_footer("OK:BACK");
}

static void enter_config(DealMode mode)
{
    s_mode = mode;
    s_row = 0U;
    s_edit = false;
    s_screen = SCR_CONFIG;
    draw_config();
}

static void start_deal(void)
{
    if (!Carousel_IsHomed())
    {
        enter_menu();
        return;
    }
    if (!Dealer_Start(s_mode, s_cfg_players[s_mode], s_cfg_per[s_mode]))
    {
        s_error = DEAL_ERR_PARAM;
        s_screen = SCR_ERROR;
        draw_error(s_error);
        return;
    }

    s_start_total = Dealer_CalcTotal(s_mode,
                                     s_cfg_players[s_mode],
                                     s_cfg_per[s_mode]);
    s_screen = SCR_RUN;
    Keys_SetRunScan(true);
    draw_run_static();
}

static void config_adjust(int8_t delta)
{
    uint8_t idx = (uint8_t)s_mode;

    if (s_mode == DEAL_MODE_TEXAS)
    {
        int16_t v = (int16_t)s_cfg_players[idx] + delta;
        if (v < 2) { v = 2; }
        if (v > DEAL_MAX_PLAYERS) { v = DEAL_MAX_PLAYERS; }
        s_cfg_players[idx] = (uint8_t)v;
    }
    else if (s_mode == DEAL_MODE_CUSTOM)
    {
        if (s_row == 0U)
        {
            int16_t v = (int16_t)s_cfg_players[idx] + delta;
            if (v < 2) { v = 2; }
            if (v > DEAL_MAX_PLAYERS) { v = DEAL_MAX_PLAYERS; }
            s_cfg_players[idx] = (uint8_t)v;

            {
                uint8_t maxp = Dealer_MaxPer(s_mode, s_cfg_players[idx]);
                if (s_cfg_per[idx] > maxp) { s_cfg_per[idx] = maxp; }
            }
        }
        else if (s_row == 1U)
        {
            int16_t v = (int16_t)s_cfg_per[idx] + delta;
            uint8_t maxp = Dealer_MaxPer(s_mode, s_cfg_players[idx]);
            if (v < 1) { v = 1; }
            if (v > (int16_t)maxp) { v = (int16_t)maxp; }
            s_cfg_per[idx] = (uint8_t)v;
        }
    }
}

static void config_ok(void)
{
    uint8_t rows = value_rows(s_mode);

    if (s_edit)
    {
        s_edit = false;
        draw_config();
        return;
    }
    if (s_row < rows)
    {
        s_edit = true;
        draw_config();
        return;
    }
    start_deal();
}

static void config_back(void)
{
    if (s_edit)
    {
        s_edit = false;
        draw_config();
        return;
    }
    enter_menu();
}

void UI_Init(void)
{
    GFX_Init();

    s_cfg_players[DEAL_MODE_DDZ]    = DDZ_PLAYERS;
    s_cfg_per[DEAL_MODE_DDZ]        = DDZ_PER_PLAYER;
    s_cfg_players[DEAL_MODE_TEXAS]  = UI_DEFAULT_TEXAS_PLAYERS;
    s_cfg_per[DEAL_MODE_TEXAS]      = TEXAS_HOLE_CARDS;
    s_cfg_players[DEAL_MODE_CUSTOM] = UI_DEFAULT_CUSTOM_PLAYERS;
    s_cfg_per[DEAL_MODE_CUSTOM]     = UI_DEFAULT_CUSTOM_PER;
    s_cfg_players[DEAL_MODE_SEQUENCE_TEST] = 3U;
    s_cfg_per[DEAL_MODE_SEQUENCE_TEST]     = 1U;

    s_mode = DEAL_MODE_DDZ;
    s_menu_sel = 0U;
    s_row = 0U;
    s_edit = false;
    s_start_total = 0U;

    GFX_Clear(COLOR_BG);
    GFX_TextCentered(48, "自动发牌机", COLOR_TEXT, COLOR_BG);
    GFX_FillRect(44, 70, 40, 2, COLOR_ACCENT);
    GFX_TextSmallCentered(80, "TM4C123G  ST7735", COLOR_MUTED, COLOR_BG);
    GFX_TextSmallCentered(94, "CARD DEALER", COLOR_MUTED, COLOR_BG);
    Delay_ms(UI_SPLASH_MS);

    enter_menu();
}

void UI_Task(KeyEvent evt)
{
    DealerStatus st;

    if (s_screen == SCR_RUN)
    {
        Dealer_GetStatus(&st);

        if (st.phase == DEAL_DONE)
        {
            Keys_SetRunScan(false);
            s_screen = SCR_DONE;
            draw_done();
            return;
        }
        if (st.phase == DEAL_ERROR)
        {
            Keys_SetRunScan(false);
            s_error = st.error;
            s_screen = SCR_ERROR;
            draw_error(s_error);
            return;
        }
        if (st.phase == DEAL_IDLE)
        {
            Keys_SetRunScan(false);
            enter_menu();
            return;
        }
        if (st.phase == DEAL_PAUSED)
        {
            Keys_SetRunScan(false);
            s_screen = SCR_PAUSED;
            draw_paused();
            return;
        }

        if ((Millis() - s_last_dyn_ms) >= 120U)
        {
            s_last_dyn_ms = Millis();
            draw_run_dynamic();
        }

        if (evt == KEY_EVT_OK)
        {
            Dealer_Pause();
        }
        else if (evt == KEY_EVT_BACK_LONG)
        {
            Dealer_Stop();
        }
        return;
    }

    switch (s_screen)
    {
    case SCR_ALIGN:
        /* 进入此页时已按住的 SW1 不能算作新的中位确认。 */
        if (!s_align_ready)
        {
            if (!Keys_IsDown(2U) && evt == KEY_EVT_NONE) { s_align_ready = true; }
        }
        else if (evt == KEY_EVT_OK)
        {
            Carousel_ConfirmCenter();
            enter_menu();
        }
        break;

    case SCR_MENU:
        if (evt == KEY_EVT_UP)
        {
            s_menu_sel = (uint8_t)((s_menu_sel + DEAL_MODE_COUNT - 1U) % DEAL_MODE_COUNT);
            draw_menu();
        }
        else if (evt == KEY_EVT_DOWN)
        {
            s_menu_sel = (uint8_t)((s_menu_sel + 1U) % DEAL_MODE_COUNT);
            draw_menu();
        }
        else if (evt == KEY_EVT_OK)
        {
            enter_config((DealMode)s_menu_sel);
        }
        else if (evt == KEY_EVT_OK_LONG)
        {
            enter_return_trim();
        }
        break;

    case SCR_RETURN_TRIM:
        if (evt == KEY_EVT_UP || evt == KEY_EVT_DOWN)
        {
            int32_t change = (int32_t)CAROUSEL_RETURN_TRIM_STEP_MS;
            int32_t limit = (int32_t)CAROUSEL_RETURN_TRIM_LIMIT_MS;
            int32_t next = s_trim_edit_ms + ((evt == KEY_EVT_UP) ? change : -change);
            if (next > limit) { next = limit; }
            if (next < -limit) { next = -limit; }
            s_trim_edit_ms = (int16_t)next;
            draw_trim_value();
        }
        else if (evt == KEY_EVT_OK)
        {
            if (Carousel_SetReturnTrim(s_trim_edit_ms)) { enter_menu(); }
            else { GFX_TextSmallCentered(124, "APPLY FAILED", COLOR_RED, COLOR_BG); }
        }
        else if (evt == KEY_EVT_BACK || evt == KEY_EVT_BACK_LONG)
        {
            enter_menu();
        }
        break;

    case SCR_CONFIG:
        if (s_edit)
        {
            if (evt == KEY_EVT_UP)        { config_adjust(1);  draw_config(); }
            else if (evt == KEY_EVT_DOWN) { config_adjust(-1); draw_config(); }
            else if (evt == KEY_EVT_OK)   { config_ok(); }
            else if (evt == KEY_EVT_BACK) { config_back(); }
        }
        else
        {
            uint8_t rows = value_rows(s_mode);

            if (evt == KEY_EVT_UP)
            {
                if (s_row == 0U) { s_row = rows; } else { s_row--; }
                draw_config();
            }
            else if (evt == KEY_EVT_DOWN)
            {
                if (s_row >= rows) { s_row = 0U; } else { s_row++; }
                draw_config();
            }
            else if (evt == KEY_EVT_OK)
            {
                config_ok();
            }
            else if (evt == KEY_EVT_BACK)
            {
                config_back();
            }
        }
        break;

    case SCR_PAUSED:
        if (evt == KEY_EVT_OK)
        {
            Dealer_Resume();
            s_screen = SCR_RUN;
            Keys_SetRunScan(true);
            draw_run_static();
        }
        else if (evt == KEY_EVT_BACK_LONG)
        {
            Dealer_Stop();
            enter_menu();
        }
        break;

    case SCR_DONE:
        if (evt == KEY_EVT_OK && s_mode != DEAL_MODE_SEQUENCE_TEST)
        {
            start_deal();
        }
        else if (evt == KEY_EVT_OK || evt == KEY_EVT_BACK || evt == KEY_EVT_BACK_LONG)
        {
            enter_menu();
        }
        break;

    case SCR_ERROR:
        if ((evt == KEY_EVT_OK) || (evt == KEY_EVT_BACK) ||
            (evt == KEY_EVT_BACK_LONG))
        {
            enter_menu();
        }
        break;

    default:
        enter_menu();
        break;
    }
}
