/*
 * buzz.h
 *
 *  Created on: 2025-07-01
 *      Author: system
 */

#ifndef BUZZ_H
#define BUZZ_H

#include <stdint.h>
#include <stdbool.h>

/*----------------------------------------------
 * 蜂鸣器配置 - 对外可见的宏定义
 *---------------------------------------------*/
#define BUZZER_PWM_IDX     PWM3_IDX    // 蜂鸣器使用的PWM通道
#define BUZZER_OUTPUT_PIN  GPIO_13      // 蜂鸣器输出引脚

/*----------------------------------------------
 * 蜂鸣器状态定义 - 对外可见的枚举
 *---------------------------------------------*/
typedef enum {
    BUZZER_STATE_IDLE,          // 空闲状态
    BUZZER_STATE_BEEP_1,        // 第一次蜂鸣
    BUZZER_STATE_PAUSE_1,       // 第一次暂停
    BUZZER_STATE_BEEP_2,        // 第二次蜂鸣
    BUZZER_STATE_PAUSE_2,       // 第二次暂停
    BUZZER_STATE_BEEP_3,        // 第三次蜂鸣
    BUZZER_STATE_LONG_PAUSE     // 长暂停（循环前）
} BuzzerState_t;

/*----------------------------------------------
 * 蜂鸣器配置结构体 - 对外可见的结构体
 *---------------------------------------------*/
typedef struct {
    BuzzerState_t state;        // 当前状态
    uint32_t start_time;        // 状态开始时间
    bool is_enabled;            // 是否启用蜂鸣器
} BuzzerCtrl_t;

/*----------------------------------------------
 * API函数声明
 *---------------------------------------------*/

/**
 * @brief 蜂鸣器初始化
 * @param 无
 * @return 无
 */
void buzzer_init(void);

/**
 * @brief 蜂鸣器循环模式更新（嘀嘀嘀，暂停一会，然后循环）
 * @param 无
 * @return 无
 * @note 需要在主循环中定期调用此函数
 */
void buzzer_update(void);

/**
 * @brief 控制蜂鸣器使能状态
 * @param enable true:启用蜂鸣器，false:禁用蜂鸣器
 * @return 无
 */
void buzzer_enable(bool enable);

#endif /* BUZZ_H */
