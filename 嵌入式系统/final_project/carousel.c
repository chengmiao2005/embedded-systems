/**
 * @file    carousel.c
 * @brief   固定中位的半圈转盘。角度按已确认的中位和电机运行时间估计。
 */
#include "carousel.h"

#include "config.h"
#include "bsp_sys.h"
#include "bsp_keys.h"
#include "motor.h"

#if CAROUSEL_MIN_DEG >= ANGLE_HOME || CAROUSEL_MAX_DEG <= ANGLE_HOME || (CAROUSEL_MAX_DEG - CAROUSEL_MIN_DEG) > 180
#error Invalid carousel operating arc.
#endif

static int16_t s_angle = ANGLE_HOME;
static bool s_position_known = false;
static int16_t s_return_trim_ms = CAROUSEL_RETURN_TRIM_DEFAULT_MS;

void Carousel_Init(void)
{
    /* 操作者已在上电前摆好中位。只登记坐标，保持电机停止。 */
    s_return_trim_ms = CAROUSEL_RETURN_TRIM_DEFAULT_MS;
    Carousel_ConfirmCenter();
}

void Carousel_ConfirmCenter(void)
{
    Motor_Stop(MOTOR_CAROUSEL);
    s_angle = ANGLE_HOME;
    s_position_known = true;
}

void Carousel_InvalidatePosition(void)
{
    s_position_known = false;
}

int16_t Carousel_StationAngle(uint8_t slot_index, uint8_t slot_count)
{
    int32_t span = CAROUSEL_MAX_DEG - CAROUSEL_MIN_DEG;
    int32_t divisions;

    if (slot_index >= slot_count || slot_count > CAROUSEL_MAX_PLAYERS + 2U)
    {
        return CAROUSEL_MAX_DEG + 1; /* MoveTo 会拒绝无效工位。 */
    }
    if (slot_count == 1U)
    {
        return ANGLE_HOME;
    }
    divisions = (int32_t)slot_count - 1;
    return (int16_t)(CAROUSEL_MIN_DEG +
                     (span * slot_index + divisions / 2) / divisions);
}

int16_t Carousel_GetAngle(void)
{
    return s_angle;
}

int16_t Carousel_GetReturnTrim(void)
{
    return s_return_trim_ms;
}

bool Carousel_SetReturnTrim(int16_t ms)
{
    if (ms < -CAROUSEL_RETURN_TRIM_LIMIT_MS || ms > CAROUSEL_RETURN_TRIM_LIMIT_MS)
    {
        return false;
    }
    s_return_trim_ms = ms;
    return true;
}

bool Carousel_IsHomed(void)
{
    return s_position_known;
}

bool Carousel_Home(volatile bool *abort)
{
    return Carousel_MoveTo(ANGLE_HOME, abort);
}

static bool stop_requested(volatile bool *abort)
{
    if (Keys_BackLongHeld())
    {
        if (abort != 0) { *abort = true; }
        return true;
    }
    return (abort != 0) && *abort;
}

static bool interrupted_move(void)
{
    Motor_Brake(MOTOR_CAROUSEL);
    Delay_ms(CAROUSEL_BRAKE_MS);
    Motor_Stop(MOTOR_CAROUSEL);
    Carousel_InvalidatePosition();
    return false;
}

static bool jog_wait(uint32_t ms, volatile bool *abort)
{
    uint32_t t0 = Millis();
    while (Millis() - t0 < ms)
    {
        if (abort && stop_requested(abort)) { return false; }
        Delay_ms(1);
    }
    return true;
}

/* 在整个移动时间内保持同一方向，只在终点或收到停止请求时制动。 */
static bool drive_pulse(bool positive, uint32_t run_ms, volatile bool *abort)
{
    bool finished;
    Motor_Run(MOTOR_CAROUSEL, positive ? 100 : -100);
    if (!jog_wait(run_ms, abort)) { return interrupted_move(); }
    Motor_Brake(MOTOR_CAROUSEL);
    finished = jog_wait(CAROUSEL_BRAKE_MS, abort);
    Motor_Stop(MOTOR_CAROUSEL);
    return finished;
}

void Carousel_TestJog(bool positive)
{
    Carousel_InvalidatePosition();
    (void)drive_pulse(positive, CAROUSEL_JOG_MS, 0);
}

bool Carousel_MoveByPulse(int16_t target, volatile bool *abort)
{
    int16_t delta;
    uint32_t degrees, run_ms;
    if (!s_position_known || target < CAROUSEL_MIN_DEG || target > CAROUSEL_MAX_DEG)
    {
        return false;
    }
    if (stop_requested(abort))
    {
        Carousel_InvalidatePosition();
        return false;
    }
    delta = target - s_angle;
    if (delta == 0) { return true; }

    /* 按 0°、90°、180° 的标定时间插值，支持任意人数及 45° 底牌位。 */
    degrees = (uint32_t)((delta > 0) ? delta : -delta);
    if (degrees <= 90U)
    {
        run_ms = (degrees * CAROUSEL_JOG_MS + 45U) / 90U;
    }
    else
    {
        run_ms = CAROUSEL_JOG_MS +
                 ((degrees - 90U) * (CAROUSEL_SWEEP_MS - CAROUSEL_JOG_MS) + 45U) / 90U;
    }
    /* 右端往左回到中位与中位往左到端点可有不同的负载，单独标定回程。 */
    if (s_angle == CAROUSEL_MIN_DEG && target == ANGLE_HOME && degrees == 90U)
    {
        run_ms = (uint32_t)((int32_t)run_ms + s_return_trim_ms);
    }
    if (run_ms == 0U) { run_ms = 1U; }
    if (!drive_pulse(delta > 0, run_ms, abort))
    {
        Carousel_InvalidatePosition();
        return false;
    }
    s_angle = target;
    return true;
}

bool Carousel_MoveTo(int16_t angle_deg, volatile bool *abort)
{
    int16_t delta;
    int16_t dir;
    uint16_t mag;
    uint32_t duration;
    uint32_t t0;
    uint32_t elapsed;
    uint32_t speed;
    uint16_t duty = CAROUSEL_RUN_PWM;
#if CAROUSEL_USE_PWM
    uint32_t start_ms;
    uint32_t ramp;
    uint32_t remaining;
#endif

    if (!s_position_known || angle_deg < CAROUSEL_MIN_DEG || angle_deg > CAROUSEL_MAX_DEG)
    {
        return false;
    }
    if (stop_requested(abort))
    {
        Carousel_InvalidatePosition();
        return false;
    }
    /* 端点往返必须穿过中位，禁止按圆周取模或从背面绕回。 */
    delta = angle_deg - s_angle;
    if (delta == 0)
    {
        return true;
    }

    dir = (delta > 0) ? 1 : -1;
    mag = (uint16_t)((delta > 0) ? delta : -delta);

    speed = (dir > 0) ? CAROUSEL_FWD_DEG_PER_SEC : CAROUSEL_REV_DEG_PER_SEC;
    duration = ((uint32_t)mag * 1000U + speed / 2U) / speed;
    if (duration == 0U)
    {
        duration = 1U;
    }

#if CAROUSEL_USE_PWM
    /* duration 初值是在巡航占空比下的时间。短行程最多花一半等效行程起步。 */
    start_ms = duration * CAROUSEL_RUN_PWM / 200U;
    if (start_ms > CAROUSEL_START_MS) { start_ms = CAROUSEL_START_MS; }
    /* 全幅段已经计入本次行程，扣掉它相对巡航多给的驱动时间。 */
    duration -= (start_ms * (100U - CAROUSEL_RUN_PWM) +
                 CAROUSEL_RUN_PWM / 2U) / CAROUSEL_RUN_PWM;
    ramp = CAROUSEL_DECEL_MS;
    if (ramp > duration - start_ms) { ramp = duration - start_ms; }
    duration += (ramp * (CAROUSEL_RUN_PWM - CAROUSEL_MIN_PWM) +
                 CAROUSEL_RUN_PWM) / (2U * CAROUSEL_RUN_PWM);
#endif

    t0 = Millis();
    for (;;)
    {
        if (stop_requested(abort))
        {
            return interrupted_move();
        }

        elapsed = Millis() - t0;
        if (elapsed > (duration + CAROUSEL_MOVE_TIMEOUT_MS))
        {
            return interrupted_move();
        }
        if (elapsed >= duration)
        {
            break;
        }

#if CAROUSEL_USE_PWM
        remaining = duration - 1U - elapsed;
        if (elapsed < start_ms)
        {
            duty = 100U; /* Motor_Run 通过 GPIO 输出与方向点动相同的电平。 */
        }
        else if (remaining < ramp)
        {
            duty = (uint16_t)(CAROUSEL_MIN_PWM +
                   ((CAROUSEL_RUN_PWM - CAROUSEL_MIN_PWM) * remaining + ramp / 2U) / ramp);
        }
        else
        {
            duty = CAROUSEL_RUN_PWM;
        }
#endif
        Motor_Run(MOTOR_CAROUSEL, (int16_t)(dir * (int16_t)duty));
        Delay_ms(1);
    }

    Motor_Brake(MOTOR_CAROUSEL);
    t0 = Millis();
    while (Millis() - t0 < CAROUSEL_BRAKE_MS + CAROUSEL_SETTLE_MS)
    {
        if (stop_requested(abort))
        {
            return interrupted_move();
        }
        Delay_ms(1);
    }

    s_angle = angle_deg;
    return true;
}
