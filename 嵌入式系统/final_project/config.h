/**
 * @file    config.h
 * @brief   智能发牌机 - 全部硬件引脚与机械参数集中配置
 *
 * 目标板 : EK-TM4C123GXL (TM4C123GH6PM, 80 MHz)
 * 显示屏 : ST7735 128x160 SPI TFT
 * 驱动   : 双路 H 桥 x1 (两路直流电机)
 *
 * 修改硬件接线时，只需要改本文件，其他 .c 文件不要出现裸引脚号。
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/* TivaWare 的 pin_map.h 需要先选择器件型号 */
#ifndef PART_TM4C123GH6PM
#define PART_TM4C123GH6PM
#endif

#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/pwm.h"
#include "driverlib/pin_map.h"

/* ==========================================================================
 * 1. 编译开关
 * ========================================================================== */

/** 是否有“出牌检测”传感器（光电/微动），1 时按传感器出牌，0 时按时间出牌。 */
#define CARD_SENSOR_ENABLED          0

/** 开机 Logo 显示时间 (ms)。 */
#define UI_SPLASH_MS                 700

/** 固件版本号，显示在主菜单右上角，方便确认烧的是哪一版。 */
#define FW_VERSION                   "V4.0"

/** 屏幕颜色顺序/方向。若显示红蓝反了改 MADCTL 的 BGR 位；若镜像改 MX/MY。 */
#define LCD_MADCTL                   0xC8

/* ==========================================================================
 * 2. ST7735 屏幕 (SSI0)
 * ==========================================================================
 * PA2 -> SCL/SCK
 * PA5 -> SDA/MOSI
 * PA3 -> CS
 * PA6 -> DC/A0
 * PA7 -> RESET
 * PA4 -> BLK (背光，可选；若直接接 3.3V 请把 LCD_BL_ENABLE 设为 0)
 */
#define LCD_BL_ENABLE                1
#define LCD_BL_ACTIVE_HIGH           1       /* BLK 高电平点亮=1；低电平点亮=0 */
#define LCD_SPI_BASE                 SSI0_BASE
#define LCD_SPI_HZ                   16000000U

#define LCD_PORT_BASE                GPIO_PORTA_BASE
#define LCD_PIN_SCK                  GPIO_PIN_2
#define LCD_PIN_MOSI                 GPIO_PIN_5
#define LCD_PIN_CS                   GPIO_PIN_3
#define LCD_PIN_DC                   GPIO_PIN_6
#define LCD_PIN_RST                  GPIO_PIN_7
#define LCD_PIN_BL                   GPIO_PIN_4

#define LCD_WIDTH                    128
#define LCD_HEIGHT                   160
/* 1.8" 128x160 常见两种玻璃：green tab 偏移 (2,1)，red tab 偏移 (0,0)。
 * 若图像整体偏移 1~2 像素，改这两个值即可。 */
#define LCD_X_OFFSET                 0
#define LCD_Y_OFFSET                 0

/* ==========================================================================
 * 3. 独立按键 (按下为低电平，内部上拉)
 * ==========================================================================
 * PE0 -> UP
 * PE1 -> DOWN
 * PF4 -> OK   (板载 SW1)
 * PF0 -> BACK (板载 SW2，注意 PF0 需要解锁)
 */
#define KEY_UP_PORT                  GPIO_PORTE_BASE
#define KEY_UP_PIN                   GPIO_PIN_0
#define KEY_DOWN_PORT                GPIO_PORTE_BASE
#define KEY_DOWN_PIN                 GPIO_PIN_1
#define KEY_OK_PORT                  GPIO_PORTF_BASE
#define KEY_OK_PIN                   GPIO_PIN_4
#define KEY_BACK_PORT                GPIO_PORTF_BASE
#define KEY_BACK_PIN                 GPIO_PIN_0

/* ==========================================================================
 * 4. 双路 H 桥 双电机：每路两个输入脚，当前用 IO 开关量 + 延时控制
 * ==========================================================================
 * 下方电机（转盘角度）:
 *   INT3 -> PB6
 *   INT4 -> PB7
 * 上方电机（发牌摩擦轮）:
 *   INT1 -> PE4
 *   INT2 -> PE5
 *
 * 实物板控制端为 INT1 至 INT4，未引出使能跳帽。
 * 下盘 PB6/PB7 在德州扑克模式中使用 PWM0 调速；上轮 PE4/PE5 保持 GPIO 点动。
 * 一路电机采用 GPIO 开关驱动时：
 *   正转：IN1=1，IN2=0
 *   反转：IN1=0，IN2=1
 *   刹车：IN1=IN2=1
 *   停止：IN1=IN2=0
 * 转盘仍按时间估计角度，实际速度要在牌仓装好后标定。
 *
 * 注意：双路 H 桥 的 GND 必须与 LaunchPad 的 GND 共地。
 */
#define MOTOR_USE_PWM                0       /* 上方发牌轮：0 GPIO，1 PWM */
#define CAROUSEL_USE_PWM             1       /* 下方转盘：1 PWM 巡航和减速，0 恢复 GPIO */

#define CAROUSEL_PWM_BASE            PWM0_BASE
#define CAROUSEL_PWM_GEN             PWM_GEN_0

#define CAROUSEL_PWM_A_PORT          GPIO_PORTB_BASE
#define CAROUSEL_PWM_A_PIN           GPIO_PIN_6
#define CAROUSEL_PWM_A_PINCFG        GPIO_PB6_M0PWM0
#define CAROUSEL_PWM_A_OUT           PWM_OUT_0
#define CAROUSEL_PWM_A_OUT_BIT       PWM_OUT_0_BIT

#define CAROUSEL_PWM_B_PORT          GPIO_PORTB_BASE
#define CAROUSEL_PWM_B_PIN           GPIO_PIN_7
#define CAROUSEL_PWM_B_PINCFG        GPIO_PB7_M0PWM1
#define CAROUSEL_PWM_B_OUT           PWM_OUT_1
#define CAROUSEL_PWM_B_OUT_BIT       PWM_OUT_1_BIT

#define FEED_PWM_BASE                PWM1_BASE
#define FEED_PWM_GEN                 PWM_GEN_1

#define FEED_PWM_A_PORT              GPIO_PORTE_BASE
#define FEED_PWM_A_PIN               GPIO_PIN_4
#define FEED_PWM_A_PINCFG            GPIO_PE4_M1PWM2
#define FEED_PWM_A_OUT               PWM_OUT_2
#define FEED_PWM_A_OUT_BIT           PWM_OUT_2_BIT

#define FEED_PWM_B_PORT              GPIO_PORTE_BASE
#define FEED_PWM_B_PIN               GPIO_PIN_5
#define FEED_PWM_B_PINCFG            GPIO_PE5_M1PWM3
#define FEED_PWM_B_OUT               PWM_OUT_3
#define FEED_PWM_B_OUT_BIT           PWM_OUT_3_BIT

/** PWM 频率 = 80MHz / 4000 = 20 kHz，避开 双路 H 桥 的可听噪声区。 */
#define MOTOR_PWM_PERIOD             4000U
#if MOTOR_PWM_PERIOD < 100U || MOTOR_PWM_PERIOD > 65535U
#error PWM period must support 1 percent resolution and fit in the generator.
#endif
#define MOTOR_PWM_CLOCK_DIV          SYSCTL_PWMDIV_1

/* ==========================================================================
 * 5. 传感器
 * ==========================================================================
 * PE2 预留。当前下盘无角度反馈，上电前由操作人对准照片中位。
 * PE3 -> 出牌检测（到 GND，内部上拉，低有效），CARD_SENSOR_ENABLED=0 时不使用
 */
#define CARD_SENSOR_PORT             GPIO_PORTE_BASE
#define CARD_SENSOR_PIN              GPIO_PIN_3
#define CARD_SENSOR_ACTIVE_LOW       1

/* ==========================================================================
 * 6. 转盘工位角度
 * ==========================================================================
 * 以照片中的牌仓朝向为 0°，全部目标和移动路径在左右各 90° 内。
 * 自定义和斗地主均匀分配玩家；德州在两个端点另留烧牌和公共牌位。
 */
#define CAROUSEL_MIN_DEG             (-90)
#define CAROUSEL_MAX_DEG             90
#define ANGLE_HOME                   0
#define DDZ_BOTTOM_ANGLE             45      /* 按本机实测视角，位于中间玩家和左侧玩家之间 */
#define CAROUSEL_MAX_PLAYERS         8

/* ==========================================================================
 * 7. 转盘运动标定参数
 * ==========================================================================
 * 两个方向在当前巡航占空比下分别标定；默认转速为估算初值。
 */
#define CAROUSEL_RUN_PWM             65U     /* 下盘巡航占空比 */
#if CAROUSEL_USE_PWM
#define CAROUSEL_FWD_DEG_PER_SEC     78U     /* 65% 巡航正向，度/秒，需实测 */
#define CAROUSEL_REV_DEG_PER_SEC     78U     /* 65% 巡航反向，度/秒，需实测 */
#else
#define CAROUSEL_FWD_DEG_PER_SEC     120U    /* GPIO 全速正向 */
#define CAROUSEL_REV_DEG_PER_SEC     120U    /* GPIO 全速反向 */
#endif
#define CAROUSEL_MIN_PWM             50U     /* 制动前的最低占空比 */
/* 1: turntable moves use a half-cosine PWM tail; 0: keep v3.9's linear tail.
 * This does not change timed jogs, return trim or the feed roller. */
#ifndef CAROUSEL_SMOOTH_DECEL
#define CAROUSEL_SMOOTH_DECEL        1
#endif
#if (CAROUSEL_SMOOTH_DECEL != 0) && (CAROUSEL_SMOOTH_DECEL != 1)
#error CAROUSEL_SMOOTH_DECEL must be 0 or 1.
#endif
#define CAROUSEL_DECEL_MS            220U    /* 靠近目标时减速，短行程自动缩短 */
#define CAROUSEL_JOG_MS              100U    /* 实机单次点动约 90° */
#define CAROUSEL_SWEEP_MS            200U    /* 连续 180° 的初值，可独立标定 */
#define CAROUSEL_RETURN_TRIM_DEFAULT_MS  2   /* 右端回中时向左多走一点，按实测值校准 */
#define CAROUSEL_RETURN_TRIM_STEP_MS     2
#define CAROUSEL_RETURN_TRIM_LIMIT_MS    30
#if CAROUSEL_RETURN_TRIM_DEFAULT_MS < -CAROUSEL_RETURN_TRIM_LIMIT_MS || CAROUSEL_RETURN_TRIM_DEFAULT_MS > CAROUSEL_RETURN_TRIM_LIMIT_MS || CAROUSEL_RETURN_TRIM_LIMIT_MS >= CAROUSEL_JOG_MS
#error Invalid carousel return trim range.
#endif
#if CAROUSEL_JOG_MS < 1 || CAROUSEL_SWEEP_MS < CAROUSEL_JOG_MS
#error Check carousel quarter-turn and half-turn times.
#endif
#define CAROUSEL_START_MS            100U    /* PWM 换位的起步上限，与点动标定分开 */
#if CAROUSEL_FWD_DEG_PER_SEC < 1 || CAROUSEL_REV_DEG_PER_SEC < 1
#error Carousel speeds must be positive.
#endif
#if CAROUSEL_MIN_PWM < 1 || CAROUSEL_MIN_PWM > CAROUSEL_RUN_PWM || CAROUSEL_RUN_PWM > 100
#error Check carousel end and cruise duty settings.
#endif
#define CAROUSEL_BRAKE_MS            180     /* 双路 H 桥 双高刹车时间 */
#define CAROUSEL_SETTLE_MS           250     /* 停稳后再发牌 */
#define CAROUSEL_MOVE_TIMEOUT_MS     6000    /* 单次移动的额外保护时间 */

/* ==========================================================================
 * 8. 发牌摩擦轮参数
 * ========================================================================== */
#define FEED_PWM                     55      /* %，仅 PWM 模式使用 */
/* 发完一张后是否反转退纸：
 *   0 = 单向发牌，发完停一下再发下一张（你的机构用这个）
 *   1 = 反转 RETRACT_MS，防止一次出两张
 */
#define FEED_REVERSE_AFTER_CARD      0
#if MOTOR_USE_PWM
#define FEED_MS                      420     /* 发一张牌，摩擦轮正转时间 */
#define RETRACT_MS                   160     /* 仅 FEED_REVERSE_AFTER_CARD=1 时使用 */
#else
#define FEED_MS                      300     /* 全速模式起始值，按实机重新标定 */
#define RETRACT_MS                   120     /* 仅 FEED_REVERSE_AFTER_CARD=1 时使用 */
#endif
#define FEED_GAP_MS                  120     /* 不反转时，两张牌之间的停顿 */
/** 发牌轮空闲时是否刹车（IN3=IN4=1），防止被牌/摩擦轮带着倒转。
 *  如果刹车时电机发热明显，改成 0 或加单向轴承。 */
#define FEED_IDLE_BRAKE              0       /* 上一版：空闲不刹车；1=空闲刹车防倒转 */
/** 转盘移动期间是否给上方发牌轮刹车。
 *  你的现象是 4→起始点这段最长，滑行的摩擦轮被牌带着倒转；
 *  只在“转盘移动”这几秒刹车，到位后松开，不会一直发热。 */
#define FEED_BRAKE_ON_MOVE           1
#define FEED_TIMEOUT_MS              1800    /* 有出牌传感器时的超时 */
#define CARD_EXIT_HOLD_MS            60      /* 传感器触发后继续转的时间 */
#define RETRACT_PWM                  45      /* %，仅 FEED_REVERSE_AFTER_CARD=1 时使用 */
#define DEAL_SETTLE_MS               120     /* 转盘到位后、发牌前的额外稳定时间 */

/* ==========================================================================
 * 9. 发牌规则限制
 * ========================================================================== */
#define DEAL_MAX_STEPS               96
#define DEAL_MIN_PLAYERS             1
#define DEAL_MAX_PLAYERS             CAROUSEL_MAX_PLAYERS
#define DEAL_MAX_PER_PLAYER          10
#define DEAL_DECK_SIZE_STANDARD      52
#define DEAL_DECK_SIZE_DOUDIZHU      54

/* 德州扑克固定参数 */
#define TEXAS_HOLE_CARDS             2
#define TEXAS_BURN_CARDS             3
#define TEXAS_COMMUNITY_CARDS        5

/* 斗地主固定参数 */
#define DDZ_PLAYERS                  3
#define DDZ_PER_PLAYER               17
#define DDZ_BOTTOM_CARDS             3

/* UI 默认参数 */
#define UI_DEFAULT_TEXAS_PLAYERS     6
#define UI_DEFAULT_CUSTOM_PLAYERS    3
#define UI_DEFAULT_CUSTOM_PER        3

#endif /* CONFIG_H */
