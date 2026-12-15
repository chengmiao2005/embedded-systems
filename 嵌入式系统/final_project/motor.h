/**
 * @file    motor.h
 * @brief   双路 H 桥驱动；转盘与送牌轮可分别选择 PWM 或 GPIO。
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
 * 下盘由 CAROUSEL_USE_PWM 选择，上轮由 MOTOR_USE_PWM 选择。
 * PWM 路按 |percent| 调节占空比；GPIO 路仅使用正负号及零值。
 */
void Motor_Run(MotorId id, int16_t percent);

/** Signed PWM timer ticks. Zero coasts, either full scale is static GPIO.
 *  For GPIO-only channels all nonzero magnitudes request full drive. */
void Motor_RunTicks(MotorId id, int32_t signed_ticks);

/** 停止：两个输入都低 */
void Motor_Stop(MotorId id);

/** H 桥刹车：两个输入都高。 */
void Motor_Brake(MotorId id);

#endif /* MOTOR_H */
