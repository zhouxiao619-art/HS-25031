/**
 ****************************************************************************************
 * @file rgb_led.c
 * @brief RGB PWM 驱动（占空比 0~RGB_PWM_ACC 混色）
 ****************************************************************************************
 */

#include "rgb_led.h"
#include "motor_driver.h"
#include "scheduler.h"
#include "xc_drv_gpio.h"
#include <stdio.h>

/** 从机上电检测后 reclaim GPIO12(PWM2 蓝) 为 PWM 输出 */
static void rgb_periph_reclaim_blue_pin(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Pin    = RGB_LED_PIN_B;
    gpio_cfg.Mux    = GPIO_Mux3;
    gpio_cfg.Dir    = GPIO_DIR_OUTPUT;
    gpio_cfg.Pull   = GPIO_NOPULL;
    gpio_cfg.Int    = NOT_INT;
    gpio_cfg.FunSel = GPIO_Dx;
    xc_gpio_init(&gpio_cfg);
}

#define RGB_PWM_ACC              1000U
#define RGB_PWM_PERIOD           79U
#define RGB_PWM_MODE             PWM_EN_MODE_EDGE_ALIGNED

#define RGB_TICK_MS              10U
#define RGB_WHITE_BLINK_HALF_TICKS (500U / RGB_TICK_MS)

typedef struct {
    uint16_t r;
    uint16_t g;
    uint16_t b;
} rgb_level_t;

static bool s_inited = false;
static rgb_effect_t s_effect = RGB_EFFECT_OFF;
static rgb_color_t s_solid_color = RGB_COLOR_OFF;
static uint16_t s_blink_phase_start = 0;
static bool s_blink_on = false;

static void rgb_pwm_init_channel(uint8_t pwm_idx, uint8_t pin)
{
    PWM_InitCfg_t pwm_cfg = {0};

    pwm_cfg.Mode         = RGB_PWM_MODE;
    pwm_cfg.DutyCycleAcc = RGB_PWM_ACC;
    pwm_cfg.DutyCycle    = 0;
    pwm_cfg.Period       = RGB_PWM_PERIOD;
    pwm_cfg.InvertDelay  = 0;
    pwm_cfg.InvertEnable = false;
    pwm_cfg.OutputPin    = pin;
    pwm_cfg.SrcClk       = PWM_CLK_SRC_32M_DIV;
    pwm_cfg.SrcEnable    = PWM_EN_SEL_SELF;
    pwm_cfg.DivClk       = PWM_CLK_DIV0;

    xc_pwm_init(pwm_idx, &pwm_cfg);
    xc_pwm_stop(pwm_idx);
}

static void rgb_pwm_set_duty(uint8_t pwm_idx, uint16_t duty)
{
    if (duty > RGB_PWM_ACC) {
        duty = RGB_PWM_ACC;
    }
    xc_pwm_dutycycle_set(pwm_idx, RGB_PWM_MODE, RGB_PWM_ACC, duty);
    if (duty > 0) {
        xc_pwm_start(pwm_idx);
    } else {
        xc_pwm_stop(pwm_idx);
    }
}

static void rgb_apply_levels(const rgb_level_t *lv)
{
    rgb_pwm_set_duty(RGB_PWM_IDX_R, lv->r);
    rgb_pwm_set_duty(RGB_PWM_IDX_G, lv->g);
    rgb_pwm_set_duty(RGB_PWM_IDX_B, lv->b);
}

static void rgb_levels_off(rgb_level_t *lv)
{
    lv->r = 0;
    lv->g = 0;
    lv->b = 0;
}

static void rgb_color_to_levels(rgb_color_t color, rgb_level_t *lv)
{
    rgb_levels_off(lv);

    switch (color) {
    case RGB_COLOR_WHITE:
        lv->r = 750;
        lv->g = 850;
        lv->b = 850;
        break;
    case RGB_COLOR_BLUE:
        lv->b = RGB_PWM_ACC;
        break;
    case RGB_COLOR_PINK:
        lv->r = RGB_PWM_ACC;
        lv->g = 280;
        lv->b = 750;
        break;
    case RGB_COLOR_RED:
        lv->r = RGB_PWM_ACC;
        break;
    case RGB_COLOR_ORANGE:
        lv->r = RGB_PWM_ACC;
        lv->g = 420;
        break;
    case RGB_COLOR_GREEN:
        lv->g = RGB_PWM_ACC;
        break;
    case RGB_COLOR_YELLOW:
        lv->r = RGB_PWM_ACC;
        lv->g = 650;
        break;
    case RGB_COLOR_OFF:
    default:
        break;
    }
}

static void rgb_show_color(rgb_color_t color)
{
    rgb_level_t lv;
    rgb_color_to_levels(color, &lv);
    rgb_apply_levels(&lv);
}

void rgb_led_init(void)
{
    rgb_periph_reclaim_blue_pin();
    rgb_pwm_init_channel(RGB_PWM_IDX_R, RGB_LED_PIN_R);
    rgb_pwm_init_channel(RGB_PWM_IDX_G, RGB_LED_PIN_G);
    rgb_pwm_init_channel(RGB_PWM_IDX_B, RGB_LED_PIN_B);

    s_inited      = true;
    s_effect      = RGB_EFFECT_OFF;
    s_solid_color = RGB_COLOR_OFF;
    s_blink_on    = false;
    rgb_show_color(RGB_COLOR_OFF);

    printf("[RGB] PWM init R=PWM4/GPIO0 G=PWM5/GPIO1 B=PWM2/GPIO12\r\n");
}

void rgb_led_set_effect(rgb_effect_t effect)
{
    if (effect > RGB_EFFECT_GREEN_SOLID) {
        effect = RGB_EFFECT_OFF;
    }
    s_effect = effect;
    s_blink_phase_start = tick;
    s_blink_on = true;

    if (effect == RGB_EFFECT_OFF) {
        rgb_show_color(RGB_COLOR_OFF);
    } else if (effect == RGB_EFFECT_WHITE_SOLID) {
        rgb_show_color(RGB_COLOR_WHITE);
    } else if (effect == RGB_EFFECT_SOLID_COLOR) {
        rgb_show_color(s_solid_color);
    }
}

void rgb_led_set_solid_color(rgb_color_t color)
{
    if (color > RGB_COLOR_YELLOW) {
        color = RGB_COLOR_OFF;
    }
    s_solid_color = color;
}

rgb_effect_t rgb_led_get_effect(void)
{
    return s_effect;
}

void rgb_led_update(void)
{
    if (!s_inited) {
        return;
    }

    switch (s_effect) {
    case RGB_EFFECT_OFF:
        return;

    case RGB_EFFECT_MOTOR_SYNC_BLUE:
        rgb_show_color(motor_is_active() ? RGB_COLOR_BLUE : RGB_COLOR_OFF);
        return;

    case RGB_EFFECT_MOTOR_SYNC_PINK:
        rgb_show_color(motor_is_active() ? RGB_COLOR_PINK : RGB_COLOR_OFF);
        return;

    case RGB_EFFECT_WHITE_SOLID:
        rgb_show_color(RGB_COLOR_WHITE);
        return;

    case RGB_EFFECT_WHITE_BLINK:
        if (scheduler_tick_elapsed(tick, &s_blink_phase_start) >= RGB_WHITE_BLINK_HALF_TICKS) {
            s_blink_phase_start = tick;
            s_blink_on = !s_blink_on;
        }
        rgb_show_color(s_blink_on ? RGB_COLOR_WHITE : RGB_COLOR_OFF);
        return;

    case RGB_EFFECT_SOLID_COLOR:
        rgb_show_color(s_solid_color);
        return;

    case RGB_EFFECT_ORANGE_BLINK:
        if (scheduler_tick_elapsed(tick, &s_blink_phase_start) >= RGB_WHITE_BLINK_HALF_TICKS) {
            s_blink_phase_start = tick;
            s_blink_on = !s_blink_on;
        }
        rgb_show_color(s_blink_on ? RGB_COLOR_ORANGE : RGB_COLOR_OFF);
        return;

    case RGB_EFFECT_GREEN_BLINK:
        if (scheduler_tick_elapsed(tick, &s_blink_phase_start) >= RGB_WHITE_BLINK_HALF_TICKS) {
            s_blink_phase_start = tick;
            s_blink_on = !s_blink_on;
        }
        rgb_show_color(s_blink_on ? RGB_COLOR_GREEN : RGB_COLOR_OFF);
        return;

    case RGB_EFFECT_GREEN_SOLID:
        rgb_show_color(RGB_COLOR_GREEN);
        return;

    default:
        break;
    }
}
