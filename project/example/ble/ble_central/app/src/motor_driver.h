/**
 ****************************************************************************************
 * @file motor_driver.h
 * @brief 马达震动驱动（PWM3 / GPIO13）
 *
 * 模式：
 *   MOTOR_MODE_STANDBY      - 待机，不震动
 *   MOTOR_MODE_CONTINUOUS   - 一直震动
 *   MOTOR_MODE_ALT_1S       - 1s 震 / 1s 停 交替
 *   MOTOR_MODE_ALT_500MS    - 0.5s 震 / 0.5s 停 交替
 *
 * @note 与 buzz.c 相同使用 PWM3_IDX + GPIO_13，勿同时初始化蜂鸣器。
 ****************************************************************************************
 */

#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "xc_drv_pwm.h"

#define MOTOR_PWM_IDX        PWM3_IDX
#define MOTOR_OUTPUT_PIN     GPIO_13

typedef enum {
    MOTOR_MODE_STANDBY = 0,
    MOTOR_MODE_CONTINUOUS,
    MOTOR_MODE_ALT_1S,
    MOTOR_MODE_ALT_500MS,
} motor_mode_t;

void motor_init(void);
void motor_set_mode(motor_mode_t mode);
/** 与 motor_set_mode 相同，但模式未变时仍重新应用（用于 BLE 同步） */
void motor_set_mode_force(motor_mode_t mode);
motor_mode_t motor_get_mode(void);
void motor_update(void);

/** 当前是否处于震动输出相位（交替模式 ON 相、常震为 true） */
bool motor_is_active(void);

#endif /* MOTOR_DRIVER_H */
