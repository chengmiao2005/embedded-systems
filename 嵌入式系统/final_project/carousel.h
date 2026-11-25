/**
 * @file    carousel.h
 * @brief   转盘回零与角度定位（L298N + 直流减速电机，计时开环 + 原点校正）
 */
#ifndef CAROUSEL_H
#define CAROUSEL_H

#include <stdint.h>
#include <stdbool.h>

void    Carousel_Init(void);
bool    Carousel_Home(volatile bool *abort);
bool    Carousel_MoveTo(int16_t angle_deg, volatile bool *abort);
int16_t Carousel_GetAngle(void);
bool    Carousel_IsHomed(void);
int16_t Carousel_PlayerAngle(uint8_t player_index);

#endif /* CAROUSEL_H */
