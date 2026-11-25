/**
 * @file    motor.c
 * @brief   双路 H 桥 双路直流电机驱动
 *
 * 当前默认 MOTOR_USE_PWM=0：四个 IN 脚只做 GPIO 开关量，转盘角度靠运行时间控制。
 * 也保留 MOTOR_USE_PWM=1 的四路 PWM 版本，方便以后改回调速。
 *
 * 下方转盘：INT3=PB6，INT4=PB7
 * 上方发牌：INT1=PE4，INT2=PE5
 * 上轮接 MOTOR-A，下盘接 MOTOR-B。
 */
#include "motor.h"

#include "config.h"

#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/pwm.h"
#include "driverlib/sysctl.h"

typedef struct
{
    uint32_t pwm_base;
    uint32_t pwm_gen;
    uint32_t out_a;
    uint32_t out_b;
    uint32_t out_a_bit;
    uint32_t out_b_bit;
    uint32_t port_a;
    uint8_t  pin_a;
    uint32_t pin_cfg_a;
    uint32_t port_b;
    uint8_t  pin_b;
    uint32_t pin_cfg_b;
} MotorHw;

static const MotorHw s_motor[2] =
{
    {
        CAROUSEL_PWM_BASE, CAROUSEL_PWM_GEN,
        CAROUSEL_PWM_A_OUT, CAROUSEL_PWM_B_OUT,
        CAROUSEL_PWM_A_OUT_BIT, CAROUSEL_PWM_B_OUT_BIT,
        CAROUSEL_PWM_A_PORT, CAROUSEL_PWM_A_PIN, CAROUSEL_PWM_A_PINCFG,
        CAROUSEL_PWM_B_PORT, CAROUSEL_PWM_B_PIN, CAROUSEL_PWM_B_PINCFG
    },
    {
        FEED_PWM_BASE, FEED_PWM_GEN,
        FEED_PWM_A_OUT, FEED_PWM_B_OUT,
        FEED_PWM_A_OUT_BIT, FEED_PWM_B_OUT_BIT,
        FEED_PWM_A_PORT, FEED_PWM_A_PIN, FEED_PWM_A_PINCFG,
        FEED_PWM_B_PORT, FEED_PWM_B_PIN, FEED_PWM_B_PINCFG
    }
};

#if MOTOR_USE_PWM
static void motor_set_outputs(MotorId id, uint16_t a_percent, uint16_t b_percent)
{
    uint32_t pulse_a;
    uint32_t pulse_b;

    if (a_percent > 100U) { a_percent = 100U; }
    if (b_percent > 100U) { b_percent = 100U; }

    pulse_a = ((uint32_t)MOTOR_PWM_PERIOD * a_percent) / 100U;
    pulse_b = ((uint32_t)MOTOR_PWM_PERIOD * b_percent) / 100U;

    PWMPulseWidthSet(s_motor[id].pwm_base, s_motor[id].out_a, pulse_a);
    PWMPulseWidthSet(s_motor[id].pwm_base, s_motor[id].out_b, pulse_b);
}
#else
static void motor_gpio_write(MotorId id, bool a_high, bool b_high)
{
    GPIOPinWrite(s_motor[id].port_a, s_motor[id].pin_a,
                 a_high ? s_motor[id].pin_a : 0U);
    GPIOPinWrite(s_motor[id].port_b, s_motor[id].pin_b,
                 b_high ? s_motor[id].pin_b : 0U);
}
#endif

void Motor_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE)) { }

#if MOTOR_USE_PWM
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM1);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM0)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM1)) { }

    /* 下方转盘：PB6/PB7 -> M0PWM0/M0PWM1 */
    GPIOPinConfigure(CAROUSEL_PWM_A_PINCFG);
    GPIOPinConfigure(CAROUSEL_PWM_B_PINCFG);
    GPIOPinTypePWM(CAROUSEL_PWM_A_PORT, CAROUSEL_PWM_A_PIN);
    GPIOPinTypePWM(CAROUSEL_PWM_B_PORT, CAROUSEL_PWM_B_PIN);

    /* 上方发牌：PE4/PE5 -> M1PWM2/M1PWM3 */
    GPIOPinConfigure(FEED_PWM_A_PINCFG);
    GPIOPinConfigure(FEED_PWM_B_PINCFG);
    GPIOPinTypePWM(FEED_PWM_A_PORT, FEED_PWM_A_PIN);
    GPIOPinTypePWM(FEED_PWM_B_PORT, FEED_PWM_B_PIN);

    PWMClockSet(CAROUSEL_PWM_BASE, MOTOR_PWM_CLOCK_DIV);
    PWMClockSet(FEED_PWM_BASE, MOTOR_PWM_CLOCK_DIV);

    PWMGenConfigure(CAROUSEL_PWM_BASE, CAROUSEL_PWM_GEN,
                    PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
    PWMGenConfigure(FEED_PWM_BASE, FEED_PWM_GEN,
                    PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);

    PWMGenPeriodSet(CAROUSEL_PWM_BASE, CAROUSEL_PWM_GEN, MOTOR_PWM_PERIOD - 1U);
    PWMGenPeriodSet(FEED_PWM_BASE, FEED_PWM_GEN, MOTOR_PWM_PERIOD - 1U);

    PWMPulseWidthSet(CAROUSEL_PWM_BASE, CAROUSEL_PWM_A_OUT, 0U);
    PWMPulseWidthSet(CAROUSEL_PWM_BASE, CAROUSEL_PWM_B_OUT, 0U);
    PWMPulseWidthSet(FEED_PWM_BASE, FEED_PWM_A_OUT, 0U);
    PWMPulseWidthSet(FEED_PWM_BASE, FEED_PWM_B_OUT, 0U);

    PWMOutputState(CAROUSEL_PWM_BASE,
                   CAROUSEL_PWM_A_OUT_BIT | CAROUSEL_PWM_B_OUT_BIT, true);
    PWMOutputState(FEED_PWM_BASE,
                   FEED_PWM_A_OUT_BIT | FEED_PWM_B_OUT_BIT, true);

    PWMGenEnable(CAROUSEL_PWM_BASE, CAROUSEL_PWM_GEN);
    PWMGenEnable(FEED_PWM_BASE, FEED_PWM_GEN);
#else
    /* 两个电机各两个普通 GPIO 输出 */
    GPIOPinTypeGPIOOutput(CAROUSEL_PWM_A_PORT, CAROUSEL_PWM_A_PIN);
    GPIOPinTypeGPIOOutput(CAROUSEL_PWM_B_PORT, CAROUSEL_PWM_B_PIN);
    GPIOPinTypeGPIOOutput(FEED_PWM_A_PORT, FEED_PWM_A_PIN);
    GPIOPinTypeGPIOOutput(FEED_PWM_B_PORT, FEED_PWM_B_PIN);

    GPIOPinWrite(CAROUSEL_PWM_A_PORT, CAROUSEL_PWM_A_PIN, 0U);
    GPIOPinWrite(CAROUSEL_PWM_B_PORT, CAROUSEL_PWM_B_PIN, 0U);
    GPIOPinWrite(FEED_PWM_A_PORT, FEED_PWM_A_PIN, 0U);
    GPIOPinWrite(FEED_PWM_B_PORT, FEED_PWM_B_PIN, 0U);
#endif

    Motor_Stop(MOTOR_CAROUSEL);
    Motor_Stop(MOTOR_FEED);
}

void Motor_Run(MotorId id, int16_t percent)
{
    bool forward;

    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED))
    {
        return;
    }
    if (percent == 0)
    {
        Motor_Stop(id);
        return;
    }

    forward = (percent > 0) ? true : false;

    if (percent < 0)
    {
        percent = (int16_t)(-percent);   /* 取绝对值 */
    }
    if (percent > 100)
    {
        percent = 100;
    }

#if MOTOR_USE_PWM
    if (forward)
    {
        motor_set_outputs(id, (uint16_t)percent, 0U);
    }
    else
    {
        motor_set_outputs(id, 0U, (uint16_t)percent);
    }
#else
    (void)percent;      /* IO 模式没有占空比，非零即全速 */
    motor_gpio_write(id, forward, !forward);
#endif
}

void Motor_Stop(MotorId id)
{
    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED))
    {
        return;
    }
#if MOTOR_USE_PWM
    motor_set_outputs(id, 0U, 0U);
#else
    motor_gpio_write(id, false, false);
#endif
}

void Motor_Brake(MotorId id)
{
    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED))
    {
        return;
    }
#if MOTOR_USE_PWM
    motor_set_outputs(id, 100U, 100U);
#else
    motor_gpio_write(id, true, true);
#endif
}
