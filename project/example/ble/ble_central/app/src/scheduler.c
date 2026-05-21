/**
 ****************************************************************************************
 *
 * @file scheduler.c
 *
 * @brief 基于定时器(TIMER1)的简单任务轮询系统实现
 *
 * TIMER1 中断 250us；数码管每 750us 调用 seg_display_update 一次；
 * g_tick/tick 仍按 1ms / 10ms 折算，业务周期不变。
 *
 ****************************************************************************************
 */

#include "scheduler.h"
#include "xc_drv_timer.h"
#include "seg_display.h"
#include "xc6xxx.h"
#include <string.h>

/*------------------------------------------------------------------------------------
 * 全局变量
 *------------------------------------------------------------------------------------*/
static scheduler_task_t *g_tasks = NULL;
static uint16_t g_task_size = 0;
static volatile uint16_t g_tick = 0; // 1ms 调度计数（仅供 scheduler 内部使用）
static bool     g_timer_inited = false;

// 单一全局时基：tick 单位为 10ms
volatile uint16_t tick = 0;
static uint8_t tick_div10ms = 0;
// TIMER1 250us 中断后，需要维持：
// 1) scheduler 的 g_tick 仍按“ms”推进
// 2) tick 仍按“10ms”推进
// 3) 数码管扫描每 750us 一步（每 3 次中断）
#define SCHEDULER_TIMER1_PERIOD_US   250u   // TIMER1 中断周期：250us => 4kHz
#define SCHEDULER_IRQS_PER_MS       (1000u / SCHEDULER_TIMER1_PERIOD_US)   // 4 次/ms
#define SCHEDULER_IRQS_PER_10MS     (10000u / SCHEDULER_TIMER1_PERIOD_US)  // 40 次/10ms
#define SCHEDULER_IRQS_PER_SEG_SCAN 3u       // 250us * 3 = 750us 扫一步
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
 * TIMER1 改为高频：数码管更高刷新率
 * 但在回调内折算 scheduler 的 ms/10ms 时基，避免改变业务任务周期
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
    // TIMER1 中断周期（timer_div_clk 约为 1MHz 时计数单位约 1us）
    xc_timer_set_value(TIMER1_IDX, SCHEDULER_TIMER1_PERIOD_US);
    xc_timer_start(TIMER1_IDX);

    // 与 arch_main bluetooth_init 中 BLE_IRQn 优先级 0 同级（数值越小越高），
    // 避免数码管扫描被 BLE 抢占导致亮度抖动
    NVIC_SetPriority((IRQn_Type)TIMER0_IRQn + TIMER1_IDX, 0);

    g_timer_inited = true;
    g_tick         = 0;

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
    // scheduler 的 g_tick 仍以 1ms 为单位推进，避免业务任务周期被加快
    static uint8_t irq_div_ms = 0;
    irq_div_ms++;
    if (irq_div_ms >= SCHEDULER_IRQS_PER_MS) {
        irq_div_ms = 0;
        scheduler_tick_update();
    }

    // 数码管：每 750us（3 次 250us 中断）前进一步，减轻 ISR 负担
    static uint8_t seg_scan_div = 0;
    seg_scan_div++;
    if (seg_scan_div >= SCHEDULER_IRQS_PER_SEG_SCAN) {
        seg_scan_div = 0;
    }

    // tick：每 10ms +1，单位为 10ms
    tick_div10ms++;
    if (tick_div10ms >= SCHEDULER_IRQS_PER_10MS) {
        tick_div10ms = 0;
        tick++;
        if (tick >= 60000) {
            tick = 0;
        }
    }
}
