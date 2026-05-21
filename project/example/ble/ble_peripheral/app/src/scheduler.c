/**
 ****************************************************************************************
 *
 * @file scheduler.c
 *
 * @brief 基于定时器(TIMER1)的简单任务轮询系统实现
 *
 * 使用 TIMER1 1ms 周期中断作为时间基准，替代 SysTick
 *
 ****************************************************************************************
 */

#include "scheduler.h"
#include "xc_drv_timer.h"
#include <string.h>

/*------------------------------------------------------------------------------------
 * 全局变量
 *------------------------------------------------------------------------------------*/
static scheduler_task_t *g_tasks = NULL;
static uint16_t g_task_size = 0;
volatile uint16_t g_tick = 0;
volatile uint16_t tick = 0;
static uint8_t s_tick_div_10ms = 0;
static bool     g_timer_inited = false;

/*------------------------------------------------------------------------------------
 * 初始化任务系统并注册任务数组
 * @param tasks 任务数组指针
 * @param task_size 任务数量
 *------------------------------------------------------------------------------------*/
int scheduler_init(scheduler_task_t *tasks, uint16_t task_size)
{
    if (tasks == NULL || task_size == 0 || task_size > SCHEDULER_MAX_TASKS) {
        return -1;
    }
    
    // 初始化任务数组，设置挂起标志为 false
    for (uint16_t i = 0; i < task_size; i++) {
        tasks[i].cnt = 0;
        tasks[i].suspend = false;
    }
    
    g_tasks = tasks;
    g_task_size = task_size;
    g_tick = 0;
    tick = 0;
    s_tick_div_10ms = 0;

    return 0;
}

/*------------------------------------------------------------------------------------
 * 更新系统时钟（在 TIMER1 中断中调用）
 *------------------------------------------------------------------------------------*/
void scheduler_tick_update(void)
{
    g_tick++;
    
    // tick 计数器溢出处理（60秒 = 60000ms）
    if (g_tick >= 60000) {
        g_tick = 0;
    }
}

/*------------------------------------------------------------------------------------
 * 执行任务调度（在主循环中调用）
 *------------------------------------------------------------------------------------*/
void scheduler_task_exec(void)
{
    if (g_tasks == NULL || g_task_size == 0) {
        return;
    }
    
    for (uint8_t i = 0; i < g_task_size; i++) {
        // 检查任务是否挂起
        if (g_tasks[i].suspend) {
            continue;
        }
        
        // 检查是否到了执行时间
        // period == 0 表示每次 tick 都执行
        if (g_tasks[i].period == 0) {
            g_tasks[i].call();
            g_tasks[i].cnt = g_tick;
        } else {
            // 计算时间差（处理溢出）
            uint16_t diff;
            if (g_tick >= g_tasks[i].cnt) {
                diff = g_tick - g_tasks[i].cnt;
            } else {
                // 处理 tick 溢出情况
                diff = (60000 - g_tasks[i].cnt) + g_tick;
            }
            
            if (diff >= g_tasks[i].period) {
                g_tasks[i].cnt = g_tick;
                g_tasks[i].call();
            }
        }
    }
}

/*------------------------------------------------------------------------------------
 * 获取当前系统时钟计数
 *------------------------------------------------------------------------------------*/
uint16_t scheduler_get_tick(void)
{
    return g_tick;
}

/*------------------------------------------------------------------------------------
 * 重置系统时钟计数
 *------------------------------------------------------------------------------------*/
void scheduler_reset_tick(void)
{
    g_tick = 0;
}

/*------------------------------------------------------------------------------------
 * 挂起指定任务
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 *------------------------------------------------------------------------------------*/
int scheduler_task_suspend(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }
    
    g_tasks[task_index].suspend = true;
    return 0;
}

/*------------------------------------------------------------------------------------
 * 恢复指定任务
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 *------------------------------------------------------------------------------------*/
int scheduler_task_resume(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }
    
    g_tasks[task_index].suspend = false;
    // 重置计数器，避免立即执行
    g_tasks[task_index].cnt = g_tick;
    return 0;
}

/*------------------------------------------------------------------------------------
 * 检查任务是否挂起
 * @param task_index 任务索引（在任务数组中的位置，从0开始）
 *------------------------------------------------------------------------------------*/
int scheduler_task_is_suspended(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }
    
    return g_tasks[task_index].suspend ? 1 : 0;
}

/*------------------------------------------------------------------------------------
 * 检查所有任务是否都挂起
 * @return true 所有任务都挂起，false 至少有一个任务未挂起
 *------------------------------------------------------------------------------------*/
bool scheduler_all_tasks_suspended(void)
{
    if (g_tasks == NULL || g_task_size == 0) {
        return true; // 没有任务，视为全部挂起
    }
    
    for (uint8_t i = 0; i < g_task_size; i++) {
        if (!g_tasks[i].suspend) {
            return false; // 至少有一个任务未挂起
        }
    }
    
    return true; // 所有任务都挂起
}

/*------------------------------------------------------------------------------------
 * 初始化任务调度定时器
 * 使用 TIMER1 周期中断，1ms tick
 *------------------------------------------------------------------------------------*/
int scheduler_timer_init(void)
{
    if (g_timer_inited) {
        return 0;
    }

    Timer_InitCfg_t timer_cfg;

    // 32M 时钟 / 分频到 1MHz，周期模式
    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32M_DIV;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_1MHzOr1K;
    timer_cfg.timer_mode    = TIMER_MODE_CYCLE;

    xc_timer_init(TIMER1_IDX, &timer_cfg);
    // 1ms = 1000us
    xc_timer_set_value(TIMER1_IDX, 1000);
    xc_timer_start(TIMER1_IDX);

    g_timer_inited = true;
    g_tick         = 0;
    tick           = 0;
    s_tick_div_10ms = 0;

    return 0;
}

/*------------------------------------------------------------------------------------
 * 停止任务调度定时器
 *------------------------------------------------------------------------------------*/
void scheduler_timer_stop(void)
{
    if (!g_timer_inited) {
        return;
    }

    xc_timer_stop(TIMER1_IDX);
    g_timer_inited = false;
}

/*------------------------------------------------------------------------------------
 * TIMER1 中断回调函数
 * 由 xc_drv_timer.c 中的 TIMER1_Handler 调用
 *------------------------------------------------------------------------------------*/
__RAM_CODE void timer1_callback(void *context)
{
    (void)context;
    scheduler_tick_update();

    s_tick_div_10ms++;
    if (s_tick_div_10ms >= 10) {
        s_tick_div_10ms = 0;
        tick++;
        if (tick >= 6000) {
            tick = 0;
        }
    }
}
