/**
 * @file    motor.c
 * @brief   上轮 MOTOR-A 接 PE4/PE5，下盘 MOTOR-B 接 PB6/PB7。
 */
#include "motor.h"
#include "config.h"
#include "driverlib/gpio.h"
#include "driverlib/pwm.h"
#include "driverlib/sysctl.h"

/* 同一 H 桥的两个输入同属一个 GPIO 端口，可用一次掩码写同时更新。 */
#if (CAROUSEL_PWM_A_PORT != CAROUSEL_PWM_B_PORT) || (FEED_PWM_A_PORT != FEED_PWM_B_PORT)
#error "Both inputs of each H-bridge must be on the same GPIO port."
#endif

typedef struct
{
    uint32_t port;
    uint8_t  pin_a;
    uint8_t  pin_b;
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
    bool     use_pwm;
    uint32_t pwm_peripheral;
    uint32_t pwm_base;
    uint32_t pwm_gen;
    uint32_t output_a;
    uint32_t output_b;
    uint32_t output_bits;
    uint32_t pin_config_a;
    uint32_t pin_config_b;
#endif
} MotorHw;

static const MotorHw s_motor[] =
{
    {
        CAROUSEL_PWM_A_PORT, CAROUSEL_PWM_A_PIN, CAROUSEL_PWM_B_PIN,
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
        CAROUSEL_USE_PWM, SYSCTL_PERIPH_PWM0, CAROUSEL_PWM_BASE, CAROUSEL_PWM_GEN,
        CAROUSEL_PWM_A_OUT, CAROUSEL_PWM_B_OUT,
        CAROUSEL_PWM_A_OUT_BIT | CAROUSEL_PWM_B_OUT_BIT,
        CAROUSEL_PWM_A_PINCFG, CAROUSEL_PWM_B_PINCFG
#endif
    },
    {
        FEED_PWM_A_PORT, FEED_PWM_A_PIN, FEED_PWM_B_PIN,
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
        MOTOR_USE_PWM, SYSCTL_PERIPH_PWM1, FEED_PWM_BASE, FEED_PWM_GEN,
        FEED_PWM_A_OUT, FEED_PWM_B_OUT,
        FEED_PWM_A_OUT_BIT | FEED_PWM_B_OUT_BIT,
        FEED_PWM_A_PINCFG, FEED_PWM_B_PINCFG
#endif
    }
};

#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
/* 每台电机最多一个引脚接 PWM；同方向变速只更新比较寄存器。 */
static uint8_t s_pwm_pin[2];

static void motor_pwm_init(const MotorHw *hw)
{
    SysCtlPeripheralEnable(hw->pwm_peripheral);
    while (!SysCtlPeripheralReady(hw->pwm_peripheral)) { }

    PWMOutputState(hw->pwm_base, hw->output_bits, false);
    PWMGenDisable(hw->pwm_base, hw->pwm_gen);
    PWMGenConfigure(hw->pwm_base, hw->pwm_gen, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
    PWMGenPeriodSet(hw->pwm_base, hw->pwm_gen, MOTOR_PWM_PERIOD);
    PWMPulseWidthSet(hw->pwm_base, hw->output_a, MOTOR_PWM_PERIOD / 2U);
    PWMPulseWidthSet(hw->pwm_base, hw->output_b, MOTOR_PWM_PERIOD / 2U);
    /* 设置 PCTL 备用。只有 Motor_Run 请求部分占空比时才打开引脚复用。 */
    GPIOPinConfigure(hw->pin_config_a);
    GPIOPinConfigure(hw->pin_config_b);
    PWMGenEnable(hw->pwm_base, hw->pwm_gen);
    PWMOutputState(hw->pwm_base, hw->output_bits, true);
}
#endif

/* 0% 和 100% 直接用 GPIO 保持低/高，避免依赖 PWM 比较器的端点行为。 */
static void motor_write_static(MotorId id, uint8_t high_pins)
{
    const MotorHw *hw = &s_motor[id];
    GPIOPinWrite(hw->port, hw->pin_a | hw->pin_b, high_pins);
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
    if (s_pwm_pin[id] != 0U)
    {
        GPIOPinTypeGPIOOutput(hw->port, s_pwm_pin[id]);
        s_pwm_pin[id] = 0U;
    }
#endif
}

void Motor_Init(void)
{
    unsigned int i;
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE)) { }

    /* 先将两路 H 桥全部置于停止电平，再初始化 PWM 外设。 */
    for (i = 0U; i < sizeof(s_motor) / sizeof(s_motor[0]); ++i)
    {
        const MotorHw *hw = &s_motor[i];
        uint8_t pins = hw->pin_a | hw->pin_b;
        GPIOPinWrite(hw->port, pins, 0U);
        GPIOPinTypeGPIOOutput(hw->port, pins);
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
        s_pwm_pin[i] = 0U;
#endif
    }

#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
    /* TM4C123 的两个模块共用系统控制器中的 PWM 时钟分频器。 */
    SysCtlPWMClockSet(MOTOR_PWM_CLOCK_DIV);
    for (i = 0U; i < sizeof(s_motor) / sizeof(s_motor[0]); ++i)
    {
        if (s_motor[i].use_pwm)
        {
            motor_pwm_init(&s_motor[i]);
        }
    }
#endif
}

void Motor_Run(MotorId id, int16_t percent)
{
    int32_t p = percent;
    if (p > 100) { p = 100; }
    if (p < -100) { p = -100; }
    Motor_RunTicks(id, (p * (int32_t)MOTOR_PWM_PERIOD) / 100);
}

void Motor_RunTicks(MotorId id, int32_t signed_ticks)
{
    const MotorHw *hw;
    uint8_t drive_pin;
    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED)) { return; }
    if (signed_ticks == 0)
    {
        Motor_Stop(id);
        return;
    }
    hw = &s_motor[id];
    drive_pin = (signed_ticks > 0) ? hw->pin_a : hw->pin_b;
#if CAROUSEL_USE_PWM || MOTOR_USE_PWM
    if (hw->use_pwm && signed_ticks > -(int32_t)MOTOR_PWM_PERIOD &&
        signed_ticks < (int32_t)MOTOR_PWM_PERIOD)
    {
        uint32_t width = (uint32_t)((signed_ticks > 0) ? signed_ticks : -signed_ticks);
        uint32_t output = (signed_ticks > 0) ? hw->output_a : hw->output_b;
        PWMPulseWidthSet(hw->pwm_base, output, width);
        if (s_pwm_pin[id] != drive_pin)
        {
            motor_write_static(id, 0U);
            GPIOPinTypePWM(hw->port, drive_pin);
            s_pwm_pin[id] = drive_pin;
        }
        return;
    }
#endif
    motor_write_static(id, drive_pin);
}

void Motor_Stop(MotorId id)
{
    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED)) { return; }
    motor_write_static(id, 0U);
}

void Motor_Brake(MotorId id)
{
    if ((id != MOTOR_CAROUSEL) && (id != MOTOR_FEED)) { return; }
    motor_write_static(id, s_motor[id].pin_a | s_motor[id].pin_b);
}
