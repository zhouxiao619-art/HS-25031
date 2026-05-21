/**
 ****************************************************************************************
 * @file motor_driver.c
 * @brief 马达震动驱动实现
 ****************************************************************************************
 */

#include "motor_driver.h"
#include "xc_drv_pwm.h"
#include "scheduler.h"
#include <stdio.h>

#define MOTOR_TICK_MS           10U
#define MOTOR_ALT_1S_TICKS      (1000U / MOTOR_TICK_MS)
#define MOTOR_ALT_500MS_TICKS   (500U / MOTOR_TICK_MS)

typedef enum {
    MOTOR_PHASE_OFF = 0,
    MOTOR_PHASE_ON,
} motor_phase_t;

static motor_mode_t s_mode = MOTOR_MODE_STANDBY;
static motor_phase_t s_phase = MOTOR_PHASE_OFF;
static uint16_t s_phase_start_tick = 0;
static bool s_pwm_inited = false;
static motor_vibe_on_cb_t s_vibe_on_cb = NULL;

static void motor_pwm_on(void)
{
    if (s_pwm_inited) {
        xc_pwm_start(MOTOR_PWM_IDX);
    }
}

static void motor_pwm_off(void)
{
    if (s_pwm_inited) {
        xc_pwm_stop(MOTOR_PWM_IDX);
    }
}

static uint16_t motor_elapsed_ticks(uint16_t now)
{
    /* tick 每 60s 回绕；若 now < start，差值会虚高并误触发 ON 相 */
    if (now < s_phase_start_tick) {
        s_phase_start_tick = now;
        return 0;
    }
    return (uint16_t)(now - s_phase_start_tick);
}

static uint16_t motor_alt_half_period_ticks(motor_mode_t mode)
{
    if (mode == MOTOR_MODE_ALT_1S) {
        return MOTOR_ALT_1S_TICKS;
    }
    if (mode == MOTOR_MODE_ALT_500MS) {
        return MOTOR_ALT_500MS_TICKS;
    }
    return 0;
}

static void motor_enter_phase(motor_phase_t phase)
{
    s_phase = phase;
    s_phase_start_tick = tick;
    if (phase == MOTOR_PHASE_ON) {
        motor_pwm_on();
    } else {
        motor_pwm_off();
    }
}

/** @param alt_start_phase 交替模式切入时的首相位（按键 ON、指令 OFF） */
static void motor_apply_mode(motor_mode_t mode, motor_phase_t alt_start_phase)
{
    switch (mode) {
    case MOTOR_MODE_CONTINUOUS:
        motor_enter_phase(MOTOR_PHASE_ON);
        break;
    case MOTOR_MODE_ALT_1S:
    case MOTOR_MODE_ALT_500MS:
        motor_enter_phase(alt_start_phase);
        break;
    case MOTOR_MODE_STANDBY:
    default:
        motor_enter_phase(MOTOR_PHASE_OFF);
        break;
    }
}

void motor_init(void)
{
    PWM_InitCfg_t pwm_cfg = {0};

    pwm_cfg.Mode         = PWM_EN_MODE_EDGE_ALIGNED;
    pwm_cfg.DutyCycleAcc = 1000;
    pwm_cfg.DutyCycle    = 500;
    pwm_cfg.Period       = 79;
    pwm_cfg.InvertDelay  = 0;
    pwm_cfg.InvertEnable = false;
    pwm_cfg.OutputPin    = MOTOR_OUTPUT_PIN;
    pwm_cfg.SrcClk       = PWM_CLK_SRC_32M_DIV;
    pwm_cfg.SrcEnable    = PWM_EN_SEL_SELF;
    pwm_cfg.DivClk       = PWM_CLK_DIV0;

    xc_pwm_init(MOTOR_PWM_IDX, &pwm_cfg);
    xc_pwm_stop(MOTOR_PWM_IDX);

    s_pwm_inited = true;
    s_mode       = MOTOR_MODE_STANDBY;
    motor_apply_mode(s_mode, MOTOR_PHASE_OFF);

    printf("[MOTOR] init PWM3 GPIO13, mode=STANDBY\r\n");
}

void motor_set_vibe_on_cb(motor_vibe_on_cb_t cb)
{
    s_vibe_on_cb = cb;
}

void motor_set_mode_force(motor_mode_t mode)
{
    if (mode > MOTOR_MODE_ALT_500MS) {
        mode = MOTOR_MODE_STANDBY;
    }
    if (s_mode == mode) {
        return;
    }
    s_mode = mode;
    /* 指令/BLE 同步：交替模式先停后震 */
    motor_apply_mode(s_mode, MOTOR_PHASE_OFF);
    printf("[MOTOR] mode=%d (force, alt start OFF)\r\n", (int)s_mode);
}

void motor_set_mode(motor_mode_t mode)
{
    if (mode > MOTOR_MODE_ALT_500MS) {
        mode = MOTOR_MODE_STANDBY;
    }
    if (s_mode == mode) {
        return;
    }
    s_mode = mode;
    /* 按键切换：交替模式先震后停 */
    motor_apply_mode(s_mode, MOTOR_PHASE_ON);
    printf("[MOTOR] mode=%d (key, alt start ON)\r\n", (int)s_mode);
}

motor_mode_t motor_get_mode(void)
{
    return s_mode;
}

bool motor_is_active(void)
{
    if (!s_pwm_inited || s_mode == MOTOR_MODE_STANDBY) {
        return false;
    }
    if (s_mode == MOTOR_MODE_CONTINUOUS) {
        return true;
    }
    return (s_phase == MOTOR_PHASE_ON);
}

void motor_update(void)
{
    if (!s_pwm_inited) {
        return;
    }

    switch (s_mode) {
    case MOTOR_MODE_STANDBY:
        return;

    case MOTOR_MODE_CONTINUOUS:
        return;

    case MOTOR_MODE_ALT_1S:
    case MOTOR_MODE_ALT_500MS: {
        uint16_t half = motor_alt_half_period_ticks(s_mode);
        if (half == 0) {
            return;
        }
        if (motor_elapsed_ticks(tick) < half) {
            return;
        }
        if (s_phase == MOTOR_PHASE_ON) {
            motor_enter_phase(MOTOR_PHASE_OFF);
        } else {
            motor_enter_phase(MOTOR_PHASE_ON);
            if (s_vibe_on_cb != NULL) {
                s_vibe_on_cb();
            }
        }
    } break;

    default:
        break;
    }
}
