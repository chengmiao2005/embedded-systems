/**
 * @file    motor.h
 * @brief   L298N 双路直流电机驱动（IO 开关量 / 可选四路 PWM）
 */
#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    MOTOR_CAROUSEL = 0,     /* 下方：转盘角度 */
    MOTOR_FEED     = 1      /* 上方：发牌摩擦轮 */
} MotorId;

void Motor_Init(void);

/**
 * @brief 设定电机方向和速度
 * @param percent -100..100，正负表示方向，0 为停止
 *
 * MOTOR_USE_PWM=0（当前默认）：只看正负，非零即全速；
 * MOTOR_USE_PWM=1：按 |percent| 输出 PWM 占空比。
 */
void Motor_Run(MotorId id, int16_t percent);

/** 停止：两个输入都低 */
void Motor_Stop(MotorId id);

/** L298N 刹车：两个输入都高（短时间使用） */
void Motor_Brake(MotorId id);

#endif /* MOTOR_H */
