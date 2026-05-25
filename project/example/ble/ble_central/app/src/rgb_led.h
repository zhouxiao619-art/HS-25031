/**
 ****************************************************************************************
 * @file rgb_led.h
 * @brief RGB 指示灯 PWM 驱动
 *
 * 引脚（芯片固定 PWM 映射）：
 *   R = GPIO0  <- PWM4
 *   G = GPIO1  <- PWM5
 *   B = SWCK/GPIO12 <- PWM2
 *
 * 颜色：白 / 蓝 / 粉 / 红 / 黄（PWM 占空比混色）
 * 灯效：蓝、粉随马达同相；白常亮、白闪烁（占空比 0~满）
 *
 * @note GPIO12 与 4G 升压键复用，勿与 4g_manager 同时使用。
 ****************************************************************************************
 */

#ifndef RGB_LED_H
#define RGB_LED_H

#include <stdint.h>
#include <stdbool.h>
#include "xc_drv_pwm.h"

#define RGB_LED_PIN_R          GPIO_0
#define RGB_LED_PIN_G          GPIO_1
#define RGB_LED_PIN_B          GPIO_12

#define RGB_PWM_IDX_R          PWM4_IDX
#define RGB_PWM_IDX_G          PWM5_IDX
#define RGB_PWM_IDX_B          PWM2_IDX

/* 白灯混色（主从共用基准；从机在 rgb_led.c 可微调 B 以贴近主机观感） */
#define RGB_LEVEL_WHITE_R      850U
#define RGB_LEVEL_WHITE_G      850U
#define RGB_LEVEL_WHITE_B      850U

typedef enum {
    RGB_COLOR_OFF = 0,
    RGB_COLOR_WHITE,
    RGB_COLOR_BLUE,
    RGB_COLOR_PINK,
    RGB_COLOR_RED,
    RGB_COLOR_ORANGE,
    RGB_COLOR_GREEN,
    RGB_COLOR_YELLOW,
} rgb_color_t;

typedef enum {
    RGB_EFFECT_OFF = 0,
    RGB_EFFECT_MOTOR_SYNC_BLUE,
    RGB_EFFECT_MOTOR_SYNC_PINK,
    RGB_EFFECT_WHITE_SOLID,
    RGB_EFFECT_WHITE_BLINK,
    RGB_EFFECT_SOLID_COLOR,
    RGB_EFFECT_ORANGE_BLINK,  /* 配对进行中 */
    RGB_EFFECT_GREEN_BLINK,  /* 未配对：未连接 */
    RGB_EFFECT_GREEN_SOLID,  /* 未配对：已连接 */
} rgb_effect_t;

void rgb_led_init(void);
void rgb_led_set_effect(rgb_effect_t effect);
void rgb_led_set_solid_color(rgb_color_t color);
rgb_effect_t rgb_led_get_effect(void);
void rgb_led_update(void);

#endif /* RGB_LED_H */
