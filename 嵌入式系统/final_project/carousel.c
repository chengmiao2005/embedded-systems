/**
 * @file    carousel.c
 * @brief   转盘回零与角度定位
 * 
 */
#include "carousel.h"

#include "config.h"
#include "bsp_sys.h"
#include "bsp_keys.h"
#include "motor.h"

#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

static int16_t s_angle = 0;
static bool    s_homed = false;

#if CAROUSEL_HAS_HOME_SWITCH
static uint8_t s_home_last = 0U;
static uint8_t s_home_cnt = 0U;
static uint8_t s_home_stable = 0U;
#endif

static int16_t wrap360(int32_t a)
{
    a %= 360;
    if (a < 0)
    {
        a += 360;
    }
    return (int16_t)a;
}

#if !CAROUSEL_ALWAYS_FORWARD
static int16_t shortest_delta(int16_t from, int16_t to)
{
    int16_t d = (int16_t)(wrap360((int32_t)to - from));

    if (d > 180)
    {
        d = (int16_t)(d - 360);
    }
    return d;
}
#endif

static int16_t move_delta(int16_t from, int16_t to)
{
#if CAROUSEL_ALWAYS_FORWARD
    return wrap360((int32_t)to - from);
#else
    return shortest_delta(from, to);
#endif
}

#if CAROUSEL_HAS_HOME_SWITCH
static bool home_raw(void)
{
    uint32_t v = GPIOPinRead(HOME_PORT, HOME_PIN) & HOME_PIN;
#if HOME_ACTIVE_LOW
    return (v == 0U);
#else
    return (v != 0U);
#endif
}

static bool home_active(void)
{
    uint8_t raw = home_raw() ? 1U : 0U;

    if (raw == s_home_last)
    {
        if (s_home_cnt < CAROUSEL_HOME_DEBOUNCE_MS)
        {
            s_home_cnt++;
        }
    }
    else
    {
        s_home_cnt = 0U;
        s_home_last = raw;
    }

    if (s_home_cnt >= CAROUSEL_HOME_DEBOUNCE_MS)
    {
        s_home_stable = raw;
    }
    return (s_home_stable != 0U);
}
#endif

void Carousel_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE)) { }

    GPIOPinTypeGPIOInput(GPIO_PORTE_BASE, HOME_PIN);
    GPIOPadConfigSet(GPIO_PORTE_BASE, HOME_PIN,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

#if CAROUSEL_HAS_HOME_SWITCH
    s_home_last = home_raw() ? 1U : 0U;
    s_home_stable = s_home_last;
    s_home_cnt = CAROUSEL_HOME_DEBOUNCE_MS;
#endif

    s_angle = 0;
    s_homed = false;
}

int16_t Carousel_PlayerAngle(uint8_t player_index)
{
    int16_t a = (int16_t)((int16_t)player_index * CAROUSEL_PLAYER_STEP_DEG);

    return wrap360(a);
}

int16_t Carousel_GetAngle(void)
{
    return s_angle;
}

bool Carousel_IsHomed(void)
{
    return s_homed;
}

bool Carousel_Home(volatile bool *abort)
{
#if CAROUSEL_HAS_HOME_SWITCH
    uint32_t t0;
    /* 如果原点传感器已经压住，先反方向退出来，保证每次都在下降沿停，
       这样重复精度最好。 */
    if (home_active())
    {
        int16_t backoff = (CAROUSEL_HOME_DIR < 0) ?
                          (int16_t)CAROUSEL_HOME_BACKOFF_PWM :
                          (int16_t)(-CAROUSEL_HOME_BACKOFF_PWM);

        Motor_Run(MOTOR_CAROUSEL, backoff);
        t0 = Millis();
        while (home_active())
        {
            if (Keys_BackLongHeld() && (abort != 0))
            {
                *abort = true;
            }
            if ((abort != 0) && (*abort))
            {
                Motor_Brake(MOTOR_CAROUSEL);
                Delay_ms(CAROUSEL_BRAKE_MS);
                s_homed = false;
                return false;
            }
            if ((Millis() - t0) > CAROUSEL_HOME_TIMEOUT_MS)
            {
                Motor_Brake(MOTOR_CAROUSEL);
                Delay_ms(CAROUSEL_BRAKE_MS);
                s_homed = false;
                return false;
            }
            Delay_ms(1);
        }
        Motor_Brake(MOTOR_CAROUSEL);
        Delay_ms(120);
    }

    Motor_Run(MOTOR_CAROUSEL, (int16_t)(CAROUSEL_HOME_DIR * CAROUSEL_HOME_PWM));
    t0 = Millis();
    while (!home_active())
    {
        if (Keys_BackLongHeld() && (abort != 0))
        {
            *abort = true;
        }
        if ((abort != 0) && (*abort))
        {
            Motor_Brake(MOTOR_CAROUSEL);
            Delay_ms(CAROUSEL_BRAKE_MS);
            s_homed = false;
            return false;
        }
        if ((Millis() - t0) > CAROUSEL_HOME_TIMEOUT_MS)
        {
            Motor_Brake(MOTOR_CAROUSEL);
            Delay_ms(CAROUSEL_BRAKE_MS);
            s_homed = false;
            return false;
        }
        Delay_ms(1);
    }

    Motor_Brake(MOTOR_CAROUSEL);
    Delay_ms(CAROUSEL_BRAKE_MS);

    s_angle = ANGLE_HOME;
    s_homed = true;
    return true;
#else
    (void)abort;
    Motor_Brake(MOTOR_CAROUSEL);
    Delay_ms(CAROUSEL_BRAKE_MS);
    /* 没有原点传感器：
     * - 第一次上电时约定转盘停在玩家 1（0°），之后保留程序跟踪的角度；
     * - 这样一局结束停靠到 0° 后，下一局不会把物理位置误认为 0°。
     * - 重新上电或急停后必须手动把转盘转回玩家 1。 */
    if (!s_homed)
    {
        s_angle = 0;
    }
    s_homed = true;
    return true;
#endif
}

bool Carousel_MoveTo(int16_t angle_deg, volatile bool *abort)
{
    int16_t target = wrap360(angle_deg);
    int16_t delta = move_delta(s_angle, target);
    int16_t dir;
    uint16_t mag;
    uint32_t duration;
    uint32_t t0;
    uint32_t elapsed;
    uint16_t ramp;

    if (delta == 0)
    {
        return true;
    }

    dir = (delta > 0) ? 1 : -1;
    mag = (uint16_t)((delta > 0) ? delta : -delta);

    duration = ((uint32_t)mag * 1000U) / (uint32_t)CAROUSEL_DEG_PER_SEC;
    duration += CAROUSEL_RAMP_COMP_MS;
    if (duration < 120U)
    {
        duration = 120U;
    }

    ramp = CAROUSEL_ACCEL_MS;
    if (ramp > (duration / 2U))
    {
        ramp = (uint16_t)(duration / 2U);
    }
    if (ramp < 1U)
    {
        ramp = 1U;
    }

    t0 = Millis();
    for (;;)
    {
        uint16_t pwm;

        if (Keys_BackLongHeld() && (abort != 0))
        {
            *abort = true;
        }
        if ((abort != 0) && (*abort))
        {
            Motor_Brake(MOTOR_CAROUSEL);
            Delay_ms(CAROUSEL_BRAKE_MS);
            s_homed = false;
            return false;
        }

        elapsed = Millis() - t0;
        if (elapsed > (duration + CAROUSEL_MOVE_TIMEOUT_MS))
        {
            Motor_Brake(MOTOR_CAROUSEL);
            Delay_ms(CAROUSEL_BRAKE_MS);
            s_homed = false;
            return false;
        }
        if (elapsed >= duration)
        {
            break;
        }

        if (elapsed < ramp)
        {
            pwm = (uint16_t)(CAROUSEL_MIN_PWM +
                  ((uint32_t)(CAROUSEL_RUN_PWM - CAROUSEL_MIN_PWM) * elapsed) / ramp);
        }
        else if (elapsed > (duration - ramp))
        {
            pwm = (uint16_t)(CAROUSEL_MIN_PWM +
                  ((uint32_t)(CAROUSEL_RUN_PWM - CAROUSEL_MIN_PWM) *
                   (duration - elapsed)) / ramp);
        }
        else
        {
            pwm = CAROUSEL_RUN_PWM;
        }

        Motor_Run(MOTOR_CAROUSEL, (int16_t)(dir * (int16_t)pwm));
        Delay_ms(1);
    }

    Motor_Brake(MOTOR_CAROUSEL);
    Delay_ms(CAROUSEL_BRAKE_MS);
    Delay_ms(CAROUSEL_SETTLE_MS);

    s_angle = target;
    s_homed = true;
    return true;
}
