/**
 * @file    carousel.h
 * @brief   半圈转盘开环定位，所有目标角度都相对于人工确认的中位。
 */
#ifndef CAROUSEL_H
#define CAROUSEL_H

#include <stdint.h>
#include <stdbool.h>

/* 上电前先手动摆好中位，初始化时只登记坐标。 */
void Carousel_Init(void);
/* 将操作者摆好的朝向登记为中位。 */
void Carousel_ConfirmCenter(void);
/* 中断运动或人为挪动后，下一次定位前必须重新确认中位。 */
void Carousel_InvalidatePosition(void);
bool Carousel_IsHomed(void);
/* 开环估计；仅当 IsHomed() 为 true 时有效。 */
int16_t Carousel_GetAngle(void);
/* 右端回中位的时间修正，单位毫秒；正值向照片左侧多走。上电使用配置默认值。 */
int16_t Carousel_GetReturnTrim(void);
bool Carousel_SetReturnTrim(int16_t ms);

/* 零起始工位编号；无效输入返回超出半圈范围的值，MoveTo 会拒绝。 */
int16_t Carousel_StationAngle(uint8_t slot_index, uint8_t slot_count);
/* 位置已知时返回中位；未知时保持静止并返回 false。 */
bool Carousel_Home(volatile bool *abort);
bool Carousel_MoveTo(int16_t angle_deg, volatile bool *abort);
/* 方向测试：一次固定脉冲，正向对应照片左侧。 */
void Carousel_TestJog(bool positive);
/* 按实测点动时长连续转到目标工位，到达后制动。 */
bool Carousel_MoveByPulse(int16_t target, volatile bool *abort);

#endif /* CAROUSEL_H */
