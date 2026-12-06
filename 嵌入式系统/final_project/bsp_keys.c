/**
 * @file    bsp_keys.c
 * @brief   按键扫描与事件队列
 */
#include "bsp_keys.h"

#include "config.h"
#include "bsp_sys.h"

#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

#define KEY_COUNT             4U
#define KEY_SCAN_MS           5U
#define KEY_DEBOUNCE_SCANS    4U     /* 4 x 5ms = 20ms */
#define KEY_LONG_MS           900U
#define KEY_QUEUE_LEN         8U

typedef struct
{
    uint32_t port;
    uint8_t  pin;
    KeyEvent short_evt;
    KeyEvent long_evt;
} KeyHw;

static const KeyHw s_hw[KEY_COUNT] =
{
    { KEY_UP_PORT,   KEY_UP_PIN,   KEY_EVT_UP,   KEY_EVT_UP   },
    { KEY_DOWN_PORT, KEY_DOWN_PIN, KEY_EVT_DOWN, KEY_EVT_DOWN },
    { KEY_OK_PORT,   KEY_OK_PIN,   KEY_EVT_OK,   KEY_EVT_OK_LONG },
    { KEY_BACK_PORT, KEY_BACK_PIN, KEY_EVT_BACK, KEY_EVT_BACK_LONG }
};

typedef struct
{
    uint8_t  stable;      /* 1 = 按下 */
    uint8_t  count;
    uint8_t  long_sent;
    uint32_t down_ms;
} KeyState;

static volatile KeyState s_keys[KEY_COUNT];
static volatile uint32_t s_last_scan = 0U;

/* Only one producer: the foreground outside RUN, SysTick on the running screen. */
static volatile KeyEvent s_queue[KEY_QUEUE_LEN];
static volatile uint8_t s_q_head = 0U;
static volatile uint8_t s_q_tail = 0U;
static volatile bool s_run_scan = false;

static void queue_push(KeyEvent evt)
{
    uint8_t next = (uint8_t)((s_q_head + 1U) % KEY_QUEUE_LEN);

    if (next != s_q_tail)       /* 队列满则丢弃最新事件 */
    {
        s_queue[s_q_head] = evt;
        s_q_head = next;
    }
}

static bool key_raw_down(uint8_t i)
{
    return ((GPIOPinRead(s_hw[i].port, s_hw[i].pin) & s_hw[i].pin) == 0U);
}

void Keys_Init(void)
{
    uint8_t i;

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) { }

    /* PF0 默认是 NMI，必须解锁后才能当 GPIO 用 */
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTF_BASE + GPIO_O_CR)  |= GPIO_PIN_0;
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0U;

    GPIOPinTypeGPIOInput(GPIO_PORTE_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_0 | GPIO_PIN_4);

    GPIOPadConfigSet(GPIO_PORTE_BASE, GPIO_PIN_0 | GPIO_PIN_1,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_0 | GPIO_PIN_4,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    for (i = 0U; i < KEY_COUNT; i++)
    {
        s_keys[i].stable    = key_raw_down(i) ? 1U : 0U;
        s_keys[i].count     = 0U;
        s_keys[i].long_sent = 0U;
        s_keys[i].down_ms   = Millis();
    }

    s_q_head = 0U;
    s_q_tail = 0U;
    s_last_scan = Millis();
}

static void scan_debounced(void)
{
    uint32_t now = Millis();
    uint8_t  i;

    if ((now - s_last_scan) < KEY_SCAN_MS)
    {
        return;
    }
    s_last_scan = now;

    for (i = 0U; i < KEY_COUNT; i++)
    {
        uint8_t down = key_raw_down(i) ? 1U : 0U;

        if (down != s_keys[i].stable)
        {
            s_keys[i].count++;
            if (s_keys[i].count >= KEY_DEBOUNCE_SCANS)
            {
                s_keys[i].count  = 0U;
                s_keys[i].stable = down;

                if (down)
                {
                    s_keys[i].down_ms   = now;
                    s_keys[i].long_sent = 0U;
                }
                else if (!s_keys[i].long_sent)
                {
                    queue_push(s_hw[i].short_evt);
                }
            }
        }
        else
        {
            s_keys[i].count = 0U;
        }

        if ((s_keys[i].stable != 0U) && (!s_keys[i].long_sent) &&
            ((now - s_keys[i].down_ms) >= KEY_LONG_MS))
        {
            s_keys[i].long_sent = 1U;
            queue_push(s_hw[i].long_evt);
        }
    }
}

void Keys_Scan(void)
{
    if (!s_run_scan) { scan_debounced(); }
}

void Keys_OnTick(void)
{
    if (s_run_scan) { scan_debounced(); }
}

void Keys_SetRunScan(bool enable)
{
    if (s_run_scan == enable) { return; }
    s_run_scan = enable;
    if (!enable)
    {
        /* No ISR producer now. A tap from RUN must not resume or start a new deal. */
        s_q_tail = s_q_head;
        if (s_keys[2].stable || key_raw_down(2U))
        {
            s_keys[2].stable = 1U;
            s_keys[2].count = 0U;
            s_keys[2].long_sent = 1U; /* Wait for release before accepting a fresh OK. */
        }
    }
}

KeyEvent Keys_GetEvent(void)
{
    KeyEvent evt;

    if (s_q_tail == s_q_head)
    {
        return KEY_EVT_NONE;
    }

    evt = s_queue[s_q_tail];
    s_q_tail = (uint8_t)((s_q_tail + 1U) % KEY_QUEUE_LEN);
    return evt;
}

bool Keys_IsDown(uint8_t index)
{
    if (index >= KEY_COUNT)
    {
        return false;
    }
    return (s_keys[index].stable != 0U);
}

bool Keys_BackLongHeld(void)
{
    static uint32_t down_ms = 0U;
    static uint8_t  down_prev = 0U;
    static uint8_t  fired = 0U;
    uint32_t now;
    uint8_t  down;

    down = key_raw_down(3U) ? 1U : 0U;
    now = Millis();

    if (down == 0U)
    {
        down_prev = 0U;
        fired = 0U;
        return false;
    }

    if (down_prev == 0U)
    {
        down_prev = 1U;
        down_ms = now;
        fired = 0U;
    }

    if ((fired == 0U) && ((now - down_ms) >= KEY_LONG_MS))
    {
        fired = 1U;
        return true;
    }
    return false;
}
