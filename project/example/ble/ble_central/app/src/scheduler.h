/**
 ****************************************************************************************
 *
 * @file scheduler.h
 *
 * @brief 基于定时器(TIMER1)的简单任务轮询系统
 *
 * 这是一个轻量级的协作式任务系统，使用 TIMER1 周期中断作为系统时钟源
 * 实现基于时间周期的任务轮询调度
 *
 ****************************************************************************************
 */

#ifndef _SCHEDULER_H_
#define _SCHEDULER_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// 系统统一时基（单位：10ms）
// 由 scheduler.c 内 TIMER1 中断按固定节拍更新
extern volatile uint16_t tick;

/** tick 计数上限：6000×10ms = 60s 后回绕为 0 */
#define SCHEDULER_TICK_WRAP_10MS        6000u

/**
 * @brief 计算 now 相对 *p_start 的 tick 数（10ms/格）；回绕时对齐 *p_start 并返回 0
 */
static inline uint16_t scheduler_tick_elapsed(uint16_t now, uint16_t *p_start)
{
    if (p_start == NULL) {
        return 0;
    }
    if (now < *p_start) {
        *p_start = now;
        return 0;
    }
    return (uint16_t)(now - *p_start);
}

/*------------------------------------------------------------------------------------
 * 配置参数
 *------------------------------------------------------------------------------------*/
#define SCHEDULER_MAX_TASKS           20     // 最大任务数量（增加到20，留有余量）

/*------------------------------------------------------------------------------------
 * 任务结构体
 *------------------------------------------------------------------------------------*/
typedef struct {
    uint16_t cnt;           // 任务计数器
    uint16_t period;       // 任务执行周期（毫秒），0表示每次tick都执行
    void (*call)(void);    // 任务函数指针
    bool suspend;          // 任务挂起标志，true表示挂起，false表示运行
} scheduler_task_t;

/*------------------------------------------------------------------------------------
 * 函数声明
 *------------------------------------------------------------------------------------*/

/**
 * @brief 初始化任务系统并注册任务数组
 * @param tasks 任务数组指针
 * @param task_size 任务数量
 * @return 0 成功，-1 失败
 */
int scheduler_init(scheduler_task_t *tasks, uint16_t task_size);

/**
 * @brief 更新系统时钟（在 TIMER1 中断中调用）
 */
void scheduler_tick_update(void);

/**
 * @brief 执行任务调度（在主循环中调用）
 */
void scheduler_task_exec(void);

/**
 * @brief 获取当前系统时钟计数
 * @return 系统时钟计数（毫秒）
 */
uint16_t scheduler_get_tick(void);

/**
 * @brief 重置系统时钟计数
 */
void scheduler_reset_tick(void);

/**
 * @brief 挂起指定任务
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 * @return 0 成功，-1 失败（索引无效）
 */
int scheduler_task_suspend(uint8_t task_index);

/**
 * @brief 恢复指定任务
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 * @return 0 成功，-1 失败（索引无效）
 */
int scheduler_task_resume(uint8_t task_index);

/**
 * @brief 检查任务是否挂起
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 * @return true 已挂起，false 未挂起，-1 索引无效
 */
int scheduler_task_is_suspended(uint8_t task_index);

/**
 * @brief 检查所有任务是否都挂起
 * @return true 所有任务都挂起，false 至少有一个任务未挂起
 */
bool scheduler_all_tasks_suspended(void);

/**
 * @brief 初始化任务调度定时器
 * @note 使用 TIMER1 1ms 周期中断作为系统时钟
 * @return 0 成功，-1 失败
 */
int scheduler_timer_init(void);

/**
 * @brief 停止任务调度定时器
 */
void scheduler_timer_stop(void);

#endif /* _SCHEDULER_H_ */
