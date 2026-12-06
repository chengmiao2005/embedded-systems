/**
 * @file    dealer.c
 * @brief   发牌规则与发牌流程状态机
 *
 * ============================================================================
 * 一、三种模式的“发牌计划”
 * ============================================================================
 *   1) 斗地主：3 人轮流各 17 张（51 张）；
 *      最后 3 张不再换人，在公共/底牌位连续发 3 张。
 *   2) 德州扑克：先每人 2 张底牌；
 *      然后 烧 1 -> 公共 3；烧 1 -> 公共 1；烧 1 -> 公共 1。
 *   3) 自定义：N 人，每人 M 张，一人一张轮流发。
 *
 * 计划被展开成 DealStep 数组。一个 DealStep 表示：
 *   “转盘去某个工位一次，然后在那个工位连续发 count 张”。
 * 大多数步骤 count=1；底牌/翻牌这类步骤 count=3。
 *
 * 斗地主：51 个单张步骤 + 1 个底牌步骤(count=3) = 52 步
 * 德州：  2N 个底牌步骤 + 3 个烧牌 + 3 个公共牌步骤 = 2N+6 步
 * 自定义：N*M 个单张步骤
 *
 
 */
#include "dealer.h"

#include "config.h"
#include "bsp_sys.h"
#include "bsp_keys.h"
#include "carousel.h"
#include "motor.h"

#include "driverlib/gpio.h"

/**
 * @brief 计划中的一步：去一个工位，连发 count 张
 *
 * station : STATION_PLAYER / STATION_COMMUNITY / STATION_BURN
 * player  : 仅 STATION_PLAYER 有效，0 表示玩家 1
 * count   : 在这个工位连续发几张（底牌/翻牌可能为 3）
 * round   : 玩家轮次，从 1 开始；公共牌/烧牌为 0
 */
typedef struct
{
    uint8_t station;
    uint8_t player;
    uint8_t count;
    uint8_t round;
} DealStep;

/**
 * @brief 一整局的发牌计划（静态分配，避免 malloc）
 *
 * steps      : 展开后的步骤数组
 * step_count : 实际步骤数
 * total_cards: 总张数
 * players    : 实际参与人数
 * per_player : 每人张数（德州固定 2）
 * rounds     : 玩家轮数（斗地主 17，德州 2，自定义 M）
 * deck_size  : 这副牌的总张数（斗地主 54，其他 52）
 */
typedef struct
{
    DealStep steps[DEAL_MAX_STEPS];
    uint8_t  step_count;
    uint16_t total_cards;
    uint8_t  players;
    uint8_t  per_player;
    uint8_t  rounds;
    uint16_t deck_size;
} DealPlan;

static DealerStatus s_st;          /* 对外状态，UI 只读这个结构 */
static DealPlan     s_plan;        /* 当前这局的计划 */
static volatile bool s_stop_req;   /* 长按返回/停止请求 */
static volatile bool s_pause_req;  /* 暂停请求 */

/**
 * @brief 往计划数组里追加一步
 * @return false 表示步骤数组已满
 */
static bool add_step(DealStep *steps, uint8_t *count,
                     uint8_t station, uint8_t player,
                     uint8_t cards, uint8_t round)
{
    if (*count >= DEAL_MAX_STEPS)
    {
        return false;
    }
    steps[*count].station = station;
    steps[*count].player  = player;
    steps[*count].count   = cards;
    steps[*count].round   = round;
    (*count)++;
    return true;
}

/**
 * @brief 根据模式/人数/每人张数，生成完整的发牌计划
 *
 * 这个函数只“排计划”，不碰电机。所有轮转顺序都在这里确定，
 * Dealer_Task() 后面只是按计划一步一步执行。
 *
 * 斗地主：外层 17 轮，内层 3 个玩家，最后追加 1 个底牌步骤。
 * 德州：  先 2 轮底牌，再按“烧 1 -> 公共 3 -> 烧 1 -> 公共 1 ->
 *         烧 1 -> 公共 1”追加。
 * 自定义：外层 M 轮，内层 N 个玩家，一人一张。
 *
 * @return false 表示张数超过牌堆或步骤数组不够
 */
static bool build_plan(DealMode mode, uint8_t players, uint8_t per_player, DealPlan *p)
{
    uint8_t i;
    uint8_t r;

    p->step_count  = 0U;
    p->total_cards = 0U;
    p->players     = players;
    p->per_player  = per_player;

    if (mode == DEAL_MODE_DDZ)
    {
        /* 斗地主参数固定：3 人、每人 17 张、底牌 3 张 */
        p->players     = DDZ_PLAYERS;
        p->per_player  = DDZ_PER_PLAYER;
        p->rounds      = DDZ_PER_PLAYER;
        p->deck_size   = DEAL_DECK_SIZE_DOUDIZHU;

        /* 第 1~17 轮：每轮玩家 1 -> 2 -> 3，一人一张 */
        for (r = 1U; r <= DDZ_PER_PLAYER; r++)
        {
            for (i = 0U; i < DDZ_PLAYERS; i++)
            {
                if (!add_step(p->steps, &p->step_count, STATION_PLAYER, i, 1U, r))
                {
                    return false;
                }
            }
        }
        /* 第 52 步：去公共位，连续发 3 张底牌（不再换工位） */
        if (!add_step(p->steps, &p->step_count, STATION_COMMUNITY, 0U,
                      DDZ_BOTTOM_CARDS, 0U))
        {
            return false;
        }
        p->total_cards = (uint16_t)(DDZ_PLAYERS * DDZ_PER_PLAYER + DDZ_BOTTOM_CARDS);
    }
    else if (mode == DEAL_MODE_TEXAS)
    {
        p->rounds    = TEXAS_HOLE_CARDS;
        p->deck_size = DEAL_DECK_SIZE_STANDARD;

        /* 每人 2 张底牌：两轮，每轮 N 个玩家各一张 */
        for (r = 1U; r <= TEXAS_HOLE_CARDS; r++)
        {
            for (i = 0U; i < players; i++)
            {
                if (!add_step(p->steps, &p->step_count, STATION_PLAYER, i, 1U, r))
                {
                    return false;
                }
            }
        }

        /* 烧牌 -> 翻牌 3 张（在公共位连发 3 张） */
        if (!add_step(p->steps, &p->step_count, STATION_BURN, 0U, 1U, 0U)) return false;
        if (!add_step(p->steps, &p->step_count, STATION_COMMUNITY, 0U, 3U, 0U)) return false;
        /* 烧牌 -> 转牌 1 张 */
        if (!add_step(p->steps, &p->step_count, STATION_BURN, 0U, 1U, 0U)) return false;
        if (!add_step(p->steps, &p->step_count, STATION_COMMUNITY, 0U, 1U, 0U)) return false;
        /* 烧牌 -> 河牌 1 张 */
        if (!add_step(p->steps, &p->step_count, STATION_BURN, 0U, 1U, 0U)) return false;
        if (!add_step(p->steps, &p->step_count, STATION_COMMUNITY, 0U, 1U, 0U)) return false;

        p->total_cards = (uint16_t)(players * TEXAS_HOLE_CARDS +
                                    TEXAS_BURN_CARDS + TEXAS_COMMUNITY_CARDS);
    }
    else if (mode == DEAL_MODE_CUSTOM || mode == DEAL_MODE_SEQUENCE_TEST)
    {
        p->rounds    = per_player;
        p->deck_size = DEAL_DECK_SIZE_STANDARD;

        /* 自定义：M 轮，每轮 N 人一人一张 */
        for (r = 1U; r <= per_player; r++)
        {
            for (i = 0U; i < players; i++)
            {
                if (!add_step(p->steps, &p->step_count, STATION_PLAYER, i, 1U, r))
                {
                    return false;
                }
            }
        }
        p->total_cards = (uint16_t)(players * per_player);
    }
    else
    {
        return false;
    }

    /* 计划必须能放进一副牌，且步骤数组不能溢出 */
    if (p->total_cards > p->deck_size)
    {
        return false;
    }
    if (p->step_count > DEAL_MAX_STEPS)
    {
        return false;
    }
    return true;
}

/**
 * @brief 自定义模式下，当前人数允许的最大每人张数
 *
 * 限制来自两处：
 *   - 一副牌 52 张：per <= 52 / players
 *   - UI 上限 DEAL_MAX_PER_PLAYER（默认 10）
 */
uint8_t Dealer_MaxPer(DealMode mode, uint8_t players)
{
    uint8_t max_per;

    if (mode == DEAL_MODE_SEQUENCE_TEST) { return 1U; }
    if (mode == DEAL_MODE_DDZ)
    {
        return DDZ_PER_PLAYER;
    }
    if (mode == DEAL_MODE_TEXAS)
    {
        return TEXAS_HOLE_CARDS;
    }
    if (players == 0U)
    {
        return 0U;
    }

    max_per = (uint8_t)(DEAL_DECK_SIZE_STANDARD / players);
    if (max_per > DEAL_MAX_PER_PLAYER)
    {
        max_per = DEAL_MAX_PER_PLAYER;
    }
    if (max_per == 0U)
    {
        max_per = 1U;
    }
    return max_per;
}

/**
 * @brief 按规则计算总张数（只用于 UI 预览和校验，不生成计划）
 */
uint16_t Dealer_CalcTotal(DealMode mode, uint8_t players, uint8_t per_player)
{
    if (mode == DEAL_MODE_DDZ)
    {
        return (uint16_t)(DDZ_PLAYERS * DDZ_PER_PLAYER + DDZ_BOTTOM_CARDS);
    }
    if (mode == DEAL_MODE_TEXAS)
    {
        return (uint16_t)(players * TEXAS_HOLE_CARDS +
                          TEXAS_BURN_CARDS + TEXAS_COMMUNITY_CARDS);
    }
    if (mode == DEAL_MODE_CUSTOM || mode == DEAL_MODE_SEQUENCE_TEST)
    {
        return (uint16_t)(players * per_player);
    }
    return 0U;
}

/**
 * @brief 参数合法性检查
 *
 * 注意：斗地主参数固定，players/per_player 传什么都会被 build_plan 强制成 3/17；
 * 这里直接返回 true，调用方不要拿传入值做显示。
 */
bool Dealer_Validate(DealMode mode, uint8_t players, uint8_t per_player)
{
    uint16_t total;
    uint16_t deck;

    if (mode >= DEAL_MODE_COUNT)
    {
        return false;
    }
    if (mode == DEAL_MODE_SEQUENCE_TEST)
    {
        return players == 3U && per_player == 1U;
    }
    if ((players < DEAL_MIN_PLAYERS) || (players > DEAL_MAX_PLAYERS))
    {
        return false;
    }

    if (mode == DEAL_MODE_DDZ)
    {
        return true;    /* 固定 3 人 17 张 */
    }

    if (mode == DEAL_MODE_TEXAS)
    {
        if (players < 2U)
        {
            return false;
        }
        total = Dealer_CalcTotal(mode, players, per_player);
        deck = DEAL_DECK_SIZE_STANDARD;
        return (total <= deck);
    }

    if ((per_player < 1U) || (per_player > Dealer_MaxPer(mode, players)))
    {
        return false;
    }
    total = Dealer_CalcTotal(mode, players, per_player);
    deck = DEAL_DECK_SIZE_STANDARD;
    return (total <= deck);
}

/**
 * @brief 上电初始化：清状态、停两个电机
 *
 * 此时还没有发牌计划，phase=IDLE。UI 会显示主菜单。
 */
void Dealer_Init(void)
{
    s_st.phase = DEAL_IDLE;
    s_st.error = DEAL_ERR_NONE;
    s_st.mode = DEAL_MODE_DDZ;
    s_st.players = 0U;
    s_st.per_player = 0U;
    s_st.total_cards = 0U;
    s_st.dealt_cards = 0U;
    s_st.step_index = 0U;
    s_st.step_count = 0U;
    s_st.step_card = 0U;
    s_st.step_cards = 0U;
    s_st.station = STATION_PLAYER;
    s_st.player = 0U;
    s_st.round = 0U;
    s_st.rounds = 0U;
    s_stop_req = false;
    s_pause_req = false;

    Motor_Stop(MOTOR_CAROUSEL);
    Motor_Stop(MOTOR_FEED);
}

/**
 * @brief 进入错误状态：立即停电机，UI 显示错误页
 */
static void set_error(DealerError err)
{
    Motor_Stop(MOTOR_CAROUSEL);
    Motor_Stop(MOTOR_FEED);
    s_st.error = err;
    s_st.phase = DEAL_ERROR;
}

/**
 * @brief 用户主动停止：回到 IDLE，错误码记为 ABORTED
 *
 * 和 set_error 的区别：主动停止不是故障，UI 应回主菜单而不是错误页。
 */
static void abort_deal(void)
{
    Motor_Stop(MOTOR_CAROUSEL);
    Motor_Stop(MOTOR_FEED);
    Carousel_InvalidatePosition();
    s_st.error = DEAL_ERR_ABORTED;
    s_st.phase = DEAL_IDLE;
    s_pause_req = false;
    s_stop_req = false;
}

/**
 * @brief 开始一局
 * @param mode       模式
 * @param players    人数（斗地主会被强制为 3）
 * @param per_player 每人张数（斗地主 17，德州 2）
 *
 * 步骤：
 *   1. 校验参数
 *   2. 生成发牌计划
 *   3. 清空已发计数
 *   4. 从第一个发牌工位开始
 */
bool Dealer_Start(DealMode mode, uint8_t players, uint8_t per_player)
{
    if (!Carousel_IsHomed() ||
        (mode == DEAL_MODE_SEQUENCE_TEST && Carousel_GetAngle() != ANGLE_HOME))
    {
        set_error(DEAL_ERR_HOME);
        return false;
    }
    if (!Dealer_Validate(mode, players, per_player))
    {
        Motor_Stop(MOTOR_CAROUSEL);
        Motor_Stop(MOTOR_FEED);
        s_st.error = DEAL_ERR_PARAM;
        s_st.phase = DEAL_ERROR;
        return false;
    }
    if (!build_plan(mode, players, per_player, &s_plan))
    {
        Motor_Stop(MOTOR_CAROUSEL);
        Motor_Stop(MOTOR_FEED);
        s_st.error = DEAL_ERR_PARAM;
        s_st.phase = DEAL_ERROR;
        return false;
    }

    s_st.phase = DEAL_MOVE;
    s_st.error = DEAL_ERR_NONE;
    s_st.mode = mode;
    s_st.players = s_plan.players;
    s_st.per_player = s_plan.per_player;
    s_st.total_cards = s_plan.total_cards;
    s_st.dealt_cards = 0U;
    s_st.step_index = 0U;
    s_st.step_count = s_plan.step_count;
    s_st.step_card = 0U;
    s_st.step_cards = 0U;
    s_st.station = STATION_PLAYER;
    s_st.player = 0U;
    s_st.round = 0U;
    s_st.rounds = s_plan.rounds;

    s_stop_req = false;
    s_pause_req = false;

    Motor_Stop(MOTOR_CAROUSEL);
    Motor_Stop(MOTOR_FEED);
    return true;
}

/**
 * @brief 把 DealStep 翻译成转盘目标角度
 *
 * 自定义和斗地主在半圆内排玩家。德州另留两个端点，避免玩家与公共牌混堆。
 */
static int16_t angle_for_step(const DealStep *step)
{
    uint8_t slot = step->player;
    if (s_st.mode == DEAL_MODE_TEXAS)
    {
        if (step->station == STATION_BURN) { return CAROUSEL_MIN_DEG; }
        if (step->station == STATION_COMMUNITY) { return CAROUSEL_MAX_DEG; }
        if (s_plan.players == 3U && slot < 2U) { slot = 1U - slot; }
        return Carousel_StationAngle(slot + 1U, s_plan.players + 2U);
    }
    if (step->station == STATION_COMMUNITY)
    {
        return DDZ_BOTTOM_ANGLE;
    }
    if (s_plan.players == 3U)
    {
        /* 以出牌口朝向观察者为准：中、左、右。 */
        static const int16_t targets[3] = { ANGLE_HOME, CAROUSEL_MAX_DEG, CAROUSEL_MIN_DEG };
        return targets[slot];
    }
    return Carousel_StationAngle(slot, s_plan.players);
}

/* 转盘移动和收尾回中时，上轮均不送牌。 */
static bool move_to_station(int16_t target)
{
    bool reached;
    if (s_st.mode != DEAL_MODE_TEXAS)
    {
        Motor_Stop(MOTOR_FEED);
        return Carousel_MoveByPulse(target, &s_stop_req);
    }
#if FEED_BRAKE_ON_MOVE
    Motor_Brake(MOTOR_FEED);
#endif
    reached = Carousel_MoveTo(target, &s_stop_req);
#if FEED_BRAKE_ON_MOVE
    Motor_Stop(MOTOR_FEED);
#endif
    return reached;
}

static void finish_plan(void)
{
    Motor_Stop(MOTOR_FEED);
    if (s_st.mode == DEAL_MODE_SEQUENCE_TEST)
    {
        Motor_Stop(MOTOR_CAROUSEL);
        /* 测试终点留在右侧；下一局开始前由操作者重新摆中。 */
        Carousel_InvalidatePosition();
        s_st.phase = DEAL_DONE;
        return;
    }
    s_st.phase = DEAL_PARK;
}

/**
 * @brief 等待 ms 毫秒，期间响应“长按返回停止”
 *
 * 为什么不用 Delay_ms(ms) 一句？
 * 因为发牌/停顿可能持续几百毫秒，用户长按返回时必须能尽快停下来。
 * 这里每 1 ms 检查一次 s_stop_req 和按键。
 *
 * @return false 表示等待期间收到停止请求
 */
static bool wait_with_stop(uint32_t ms)
{
    uint32_t t0 = Millis();

    while ((Millis() - t0) < ms)
    {
        if (Keys_BackLongHeld())
        {
            s_stop_req = true;
        }
        if (s_stop_req)
        {
            return false;
        }
        Delay_ms(1);
    }
    return !s_stop_req;
}

/**
 * @brief 发牌状态机主循环
 *
 * 主循环每轮调用一次。每次调用通常只推进一个阶段：
 *   MOVE -> SETTLE -> FEED -> RETRACT -> ...
 * 这样 UI 可以在两次调用之间刷新进度，按键也能及时响应。
 *
 * 注意：
 *   - 进入本函数时如果 s_stop_req=true，立刻停电机并回到 IDLE；
 *   - 本函数内部会阻塞（等转盘/等发牌/等停顿），但 wait_with_stop()
 *     会在阻塞期间响应长按返回。
 */
void Dealer_Task(void)
{
    DealStep *step;
    int16_t angle;

    if (s_stop_req)
    {
        abort_deal();
        return;
    }

    switch (s_st.phase)
    {
    /* 这些状态不需要电机动作，直接返回 */
    case DEAL_IDLE:
    case DEAL_DONE:
    case DEAL_ERROR:
    case DEAL_PAUSED:
        return;

    /* ------------------------------------------------------------------
     * MOVE：转盘走到当前步骤的工位
     *
     * step_index 指向 s_plan.steps[] 中的一步。
     * 进入新步骤时，把 step_cards 复制成这一步的 count，并把 step_card 清零。
     * 如果是从 PAUSED 恢复，station/player/step_cards/round 都相等，
     * 不会清零 step_card，保证同一工位连发不会重复发。
     * ------------------------------------------------------------------ */
    case DEAL_MOVE:
        if (s_pause_req)
        {
            s_st.phase = DEAL_PAUSED;
            return;
        }
        if (s_st.step_index >= s_st.step_count)
        {
            /* 防御性处理：正常流程不会走到这里 */
            finish_plan();
            return;
        }
        step = &s_plan.steps[s_st.step_index];
        if ((s_st.station != step->station) ||
            (s_st.player != step->player) ||
            (s_st.step_cards != step->count) ||
            (s_st.round != step->round))
        {
            s_st.station = step->station;
            s_st.player = step->player;
            s_st.step_cards = step->count;
            s_st.round = step->round;
            s_st.step_card = 0U;
        }

        angle = angle_for_step(step);
        if (!move_to_station(angle))
        {
            if (s_stop_req)
            {
                abort_deal();
            }
            else
            {
                set_error(DEAL_ERR_MOVE);
            }
            return;
        }
        s_st.phase = DEAL_SETTLE;
        return;

    /* ------------------------------------------------------------------
     * SETTLE：转盘到位后等 120 ms，防止还没停稳就发牌
     * 这里也检查暂停请求，用户按 OK 后可以停在这里。
     * ------------------------------------------------------------------ */
    case DEAL_SETTLE:
        if (s_pause_req)
        {
            s_st.phase = DEAL_PAUSED;
            return;
        }
        if (!wait_with_stop(DEAL_SETTLE_MS))
        {
            abort_deal();
            return;
        }
        s_st.phase = DEAL_FEED;
        return;

    /* ------------------------------------------------------------------
     * FEED：上方发牌电机转，送出一张牌
     *
     * CARD_SENSOR_ENABLED=0（当前）：
     *   按 FEED_MS 定时，时间到就停。
     * CARD_SENSOR_ENABLED=1：
     *   等 PE3 出牌传感器触发；超时则报“发牌超时”。
     *
     * 发完后 phase=RETRACT，由下一步处理停顿/可选反转。
     * ------------------------------------------------------------------ */
    case DEAL_FEED:
        /* A short OK during SETTLE may be delivered immediately before FEED. */
        if (s_pause_req)
        {
            s_st.phase = DEAL_PAUSED;
            return;
        }
        if (s_st.dealt_cards >= s_st.total_cards)
        {
            set_error(DEAL_ERR_DECK);
            return;
        }

        Motor_Run(MOTOR_FEED, FEED_PWM);
#if CARD_SENSOR_ENABLED
        {
            uint32_t t0 = Millis();
            bool seen = false;

            while ((Millis() - t0) < FEED_TIMEOUT_MS)
            {
                uint32_t v = GPIOPinRead(CARD_SENSOR_PORT, CARD_SENSOR_PIN) & CARD_SENSOR_PIN;
#if CARD_SENSOR_ACTIVE_LOW
                if (v == 0U)
#else
                if (v != 0U)
#endif
                {
                    seen = true;
                    break;
                }
                if (Keys_BackLongHeld())
                {
                    s_stop_req = true;
                }
                if (s_stop_req)
                {
                    Motor_Stop(MOTOR_FEED);
                    abort_deal();
                    return;
                }
                Delay_ms(1);
            }
            if (!seen)
            {
                Motor_Stop(MOTOR_FEED);
                set_error(DEAL_ERR_FEED);
                return;
            }
            if (!wait_with_stop(CARD_EXIT_HOLD_MS))
            {
                Motor_Stop(MOTOR_FEED);
                abort_deal();
                return;
            }
        }
#else
        if (!wait_with_stop(FEED_MS))
        {
            Motor_Stop(MOTOR_FEED);
            abort_deal();
            return;
        }
#endif
        Motor_Stop(MOTOR_FEED);
        s_st.phase = DEAL_RETRACT;
        return;

    /* ------------------------------------------------------------------
     * RETRACT：一张牌发完后的处理
     *
     * FEED_REVERSE_AFTER_CARD=0（当前）：
     *   不反转，只停 FEED_GAP_MS，然后继续下一张。
     * FEED_REVERSE_AFTER_CARD=1：
     *   反转 RETRACT_MS，把下一张牌推回去，防止一次出两张。
     *
     * 计数顺序（很重要）：
     *   1. 先 dealt_cards++ / step_card++（表示这张确实发出去了）
     *   2. 如果 step_card < step_cards，还在同一工位，回 FEED
     *   3. 否则 step_index++，换下一个工位
     *   4. 如果所有步骤完成，进 DONE（或 PARK）
     * ------------------------------------------------------------------ */
    case DEAL_RETRACT:
#if FEED_REVERSE_AFTER_CARD
        /* 可选：反转退纸，防止一次出两张 */
        Motor_Run(MOTOR_FEED, -RETRACT_PWM);
        if (!wait_with_stop(RETRACT_MS))
        {
            Motor_Stop(MOTOR_FEED);
            abort_deal();
            return;
        }
        Motor_Stop(MOTOR_FEED);
#if FEED_IDLE_BRAKE
        Motor_Brake(MOTOR_FEED);        /* 防止移动工位时被牌带着倒转 */
#endif
#else
        /* 单向发牌：发完不反转，只停一下 */
#if FEED_IDLE_BRAKE
        Motor_Brake(MOTOR_FEED);
#else
        Motor_Stop(MOTOR_FEED);
#endif
        if (!wait_with_stop(FEED_GAP_MS))
        {
            abort_deal();
            return;
        }
#endif

        s_st.dealt_cards++;
        s_st.step_card++;

        if (s_st.step_card < s_st.step_cards)
        {
            if (s_pause_req)
            {
                s_st.phase = DEAL_PAUSED;
                return;
            }
            s_st.phase = DEAL_FEED;         /* 同一工位连发（如底牌/翻牌） */
            return;
        }

        s_st.step_index++;
        s_st.step_card = 0U;

        if (s_st.step_index >= s_st.step_count)
        {
            finish_plan();
            return;
        }

        if (s_pause_req)
        {
            s_st.phase = DEAL_PAUSED;
            return;
        }
        s_st.phase = DEAL_MOVE;
        return;

    /* ------------------------------------------------------------------
     * PARK：按有符号角差在半圆内回到照片中位，到达后才显示完成。
     * ------------------------------------------------------------------ */
    case DEAL_PARK:
        if (!move_to_station(ANGLE_HOME))
        {
            if (s_stop_req) { abort_deal(); }
            else { set_error(DEAL_ERR_MOVE); }
            return;
        }
        s_st.phase = DEAL_DONE;
        return;

    default:
        s_st.phase = DEAL_IDLE;
        return;
    }
}

/**
 * @brief 请求暂停
 *
 * 只是置位，真正进入 PAUSED 要等 Dealer_Task() 走到安全点：
 *   MOVE 顶部、SETTLE、或一张牌发完之后。
 * 不会在电机正转的中途硬停，避免把牌卡在摩擦轮里。
 */
void Dealer_Pause(void)
{
    if ((s_st.phase == DEAL_MOVE) ||
        (s_st.phase == DEAL_SETTLE) || (s_st.phase == DEAL_FEED) ||
        (s_st.phase == DEAL_RETRACT) || (s_st.phase == DEAL_PARK))
    {
        s_pause_req = true;
    }
}

/**
 * @brief 从暂停恢复
 *
 * 不直接回到 FEED，而是回 MOVE 重新对准当前工位：
 * 暂停期间转盘可能被手碰到，重新定位更安全。
 * step_card/step_cards 会保留，所以不会重复发同一张。
 */
void Dealer_Resume(void)
{
    if (s_st.phase == DEAL_PAUSED)
    {
        s_pause_req = false;
        /* 重新对准当前工位，避免暂停期间转盘被碰到 */
        s_st.phase = DEAL_MOVE;
    }
}

/**
 * @brief 请求停止
 *
 * 运行中：置位 s_stop_req，Carousel_MoveTo()/wait_with_stop() 会尽快返回；
 * 暂停中：直接 abort，回到 IDLE。
 */
void Dealer_Stop(void)
{
    s_stop_req = true;
    if (s_st.phase == DEAL_PAUSED)
    {
        abort_deal();
    }
}

/**
 * @brief 给 UI 拷贝一份当前状态（按值拷贝，UI 不能直接改内部状态）
 */
void Dealer_GetStatus(DealerStatus *out)
{
    if (out != 0)
    {
        *out = s_st;
    }
}
