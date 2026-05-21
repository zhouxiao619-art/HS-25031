/**
 ****************************************************************************************
 *
 * @file scheduler.c
 *
 * @brief 基于定时器(TIMER1)的简单任务轮询系统实现
 *
 * 与 ble_central 一致：TIMER1 1ms 中断；g_tick 单位 1ms；tick 单位 10ms。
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
static volatile uint16_t g_tick = 0;
static bool     g_timer_inited = false;

volatile uint16_t tick = 0;
static uint8_t s_tick_div_10ms = 0;

/** TIMER1 周期 1ms（与主机 scheduler 一致） */
#define SCHEDULER_TIMER1_PERIOD_US     1000u
#define SCHEDULER_TICK_DIV_10MS        10u
/** tick 回绕：6000×10ms = 60s（与主机一致） */
#define SCHEDULER_TICK_WRAP_10MS       6000u
/** g_tick 回绕：60000×1ms = 60s */
#define SCHEDULER_GTICK_WRAP_MS        60000u

/*------------------------------------------------------------------------------------
 * 初始化任务系统并注册任务数组
 *------------------------------------------------------------------------------------*/
int scheduler_init(scheduler_task_t *tasks, uint16_t task_size)
{
    if (tasks == NULL || task_size == 0 || task_size > SCHEDULER_MAX_TASKS) {
        return -1;
    }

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

void scheduler_tick_update(void)
{
    g_tick++;

    if (g_tick >= SCHEDULER_GTICK_WRAP_MS) {
        g_tick = 0;
    }
}

void scheduler_task_exec(void)
{
    if (g_tasks == NULL || g_task_size == 0) {
        return;
    }

    for (uint8_t i = 0; i < g_task_size; i++) {
        if (g_tasks[i].suspend) {
            continue;
        }

        if (g_tasks[i].period == 0) {
            g_tasks[i].call();
            g_tasks[i].cnt = g_tick;
        } else {
            uint16_t diff;
            if (g_tick >= g_tasks[i].cnt) {
                diff = g_tick - g_tasks[i].cnt;
            } else {
                diff = (SCHEDULER_GTICK_WRAP_MS - g_tasks[i].cnt) + g_tick;
            }

            if (diff >= g_tasks[i].period) {
                g_tasks[i].cnt = g_tick;
                g_tasks[i].call();
            }
        }
    }
}

uint16_t scheduler_get_tick(void)
{
    return g_tick;
}

void scheduler_reset_tick(void)
{
    g_tick = 0;
    tick   = 0;
    s_tick_div_10ms = 0;
}

int scheduler_task_suspend(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }

    g_tasks[task_index].suspend = true;
    return 0;
}

int scheduler_task_resume(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }

    g_tasks[task_index].suspend = false;
    g_tasks[task_index].cnt = g_tick;
    return 0;
}

int scheduler_task_is_suspended(uint8_t task_index)
{
    if (g_tasks == NULL || task_index >= g_task_size) {
        return -1;
    }

    return g_tasks[task_index].suspend ? 1 : 0;
}

bool scheduler_all_tasks_suspended(void)
{
    if (g_tasks == NULL || g_task_size == 0) {
        return true;
    }

    for (uint8_t i = 0; i < g_task_size; i++) {
        if (!g_tasks[i].suspend) {
            return false;
        }
    }

    return true;
}

int scheduler_timer_init(void)
{
    if (g_timer_inited) {
        return 0;
    }

    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32M_DIV;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_1MHzOr1K;
    timer_cfg.timer_mode    = TIMER_MODE_CYCLE;

    xc_timer_init(TIMER1_IDX, &timer_cfg);
    xc_timer_set_value(TIMER1_IDX, SCHEDULER_TIMER1_PERIOD_US);
    xc_timer_start(TIMER1_IDX);

    g_timer_inited = true;
    g_tick         = 0;
    tick           = 0;
    s_tick_div_10ms = 0;

    return 0;
}

void scheduler_timer_stop(void)
{
    if (!g_timer_inited) {
        return;
    }

    xc_timer_stop(TIMER1_IDX);
    g_timer_inited = false;
}

__RAM_CODE void timer1_callback(void *context)
{
    (void)context;
    scheduler_tick_update();

    s_tick_div_10ms++;
    if (s_tick_div_10ms >= SCHEDULER_TICK_DIV_10MS) {
        s_tick_div_10ms = 0;
        tick++;
        if (tick >= SCHEDULER_TICK_WRAP_10MS) {
            tick = 0;
        }
    }
}
