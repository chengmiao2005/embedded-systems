/**
 * @file    dealer.h
 * @brief   发牌规则与发牌流程状态机
 */
#ifndef DEALER_H
#define DEALER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    DEAL_MODE_DDZ = 0,       /* 斗地主：3 人 x 17 张 + 3 张底牌 */
    DEAL_MODE_TEXAS,         /* 德州扑克：每人 2 张底牌 + 烧牌 + 公共牌 */
    DEAL_MODE_CUSTOM,        /* 自定义：N 人 x M 张，轮流发 */
    DEAL_MODE_SEQUENCE_TEST, /* 单轮实机检查：中间、左端、右端，各发一张 */
    DEAL_MODE_COUNT
} DealMode;

typedef enum
{
    STATION_PLAYER = 0,
    STATION_COMMUNITY,
    STATION_BURN
} DealStation;

typedef enum
{
    DEAL_IDLE = 0,
    DEAL_MOVE,
    DEAL_SETTLE,
    DEAL_FEED,
    DEAL_RETRACT,
    DEAL_PARK,
    DEAL_PAUSED,
    DEAL_DONE,
    DEAL_ERROR
} DealerPhase;

typedef enum
{
    DEAL_ERR_NONE = 0,
    DEAL_ERR_HOME,
    DEAL_ERR_MOVE,
    DEAL_ERR_FEED,
    DEAL_ERR_DECK,
    DEAL_ERR_PARAM,
    DEAL_ERR_ABORTED
} DealerError;

typedef struct
{
    DealerPhase phase;
    DealerError error;
    DealMode    mode;
    uint8_t     players;
    uint8_t     per_player;
    uint16_t    total_cards;
    uint16_t    dealt_cards;
    uint8_t     step_index;
    uint8_t     step_count;
    uint8_t     step_card;
    uint8_t     step_cards;
    uint8_t     station;        /* DealStation */
    uint8_t     player;
    uint8_t     round;
    uint8_t     rounds;
} DealerStatus;

void     Dealer_Init(void);
bool     Dealer_Start(DealMode mode, uint8_t players, uint8_t per_player);
void     Dealer_Task(void);

void     Dealer_Pause(void);
void     Dealer_Resume(void);
void     Dealer_Stop(void);

void     Dealer_GetStatus(DealerStatus *out);
uint8_t  Dealer_MaxPer(DealMode mode, uint8_t players);
uint16_t Dealer_CalcTotal(DealMode mode, uint8_t players, uint8_t per_player);
bool     Dealer_Validate(DealMode mode, uint8_t players, uint8_t per_player);

#endif /* DEALER_H */
