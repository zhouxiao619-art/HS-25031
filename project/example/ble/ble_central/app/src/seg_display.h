#ifndef __SEG_DISPLAY_H__
#define __SEG_DISPLAY_H__

#include <stdint.h>
#include <stdbool.h>
#include "xc_drv_gpio.h" // 你现有的GPIO接口声明处

// —— 配置 ——
// 数码管矩阵脚（GPIO6/10 已用于 BAT/CHE，段选改到 16/17）
#define SEG_PIN_1  GPIO_3
#define SEG_PIN_2  GPIO_16
#define SEG_PIN_3  GPIO_21   /* GPIO7 已用于电量 ADC */
#define SEG_PIN_4  GPIO_8
#define SEG_PIN_5  GPIO_9
#define SEG_PIN_6  GPIO_17

#define SEG_PIN_COUNT 6
#define SEG_DIGIT_COUNT 3
#define  WHITE_LED   25
#define  BLUE_LED    26
#define  ORANGE_LED  24
                         //温度图标
// 刷新时每个段点亮的微秒延时（可调整，太大占用CPU，太小亮度低）
#define SEG_SEG_ON_US 200  // 200 µs 每段脉冲（位内逐段扫描）

// 指示灯状态定义
typedef enum {
    LED_OFF = 0,
    LED_ON,
    LED_BLINK
} LedState_t;

// 蓝色指示灯控制结构
typedef struct {
    LedState_t state;
    uint8_t blink_count;
    uint16_t last_blink_time;
    uint16_t cycle_start_time;
    uint8_t cycle_count;
    bool continuous_blink;  // 持续闪烁标志：true=持续闪烁（电量<=5%），false=循环闪烁后停止（电量<=30%）
} BlueLedCtrl_t;

// 白色指示灯控制结构
typedef struct {
    LedState_t state;
    uint16_t start_time;
    bool touch_triggered;
    bool charging_triggered;
    uint16_t last_blink_time;
} WhiteLedCtrl_t;

// 橙色指示灯控制结构
typedef struct {
    LedState_t state;
    uint16_t start_time;
    bool touch_triggered;
    bool temp_triggered;
    uint16_t last_blink_time;
} OrangeLedCtrl_t;

// 显示控制结构
typedef struct {
    bool active;
    uint16_t start_time;
    bool touch_triggered;
} DisplayCtrl_t;

// 外部变量声明
extern BlueLedCtrl_t blue_led;
extern WhiteLedCtrl_t white_led;
extern OrangeLedCtrl_t orange_led;
extern DisplayCtrl_t display_ctrl;

// API
void seg_display_init(void);                // 初始化（GPIO）
void seg_display_set_value(float value);    // 设置要显示的值（例如 36.3）
void seg_display_clear(void);               // 清屏
void seg_display_show_dash(void);           // 显示"- - -"
void seg_display_show_fff(void);            // 显示"FFF"
void seg_display_update(void);              // 周期调用（建议放 TIMER 中断或每 ~2ms 调用一次）
void seg_display_state_update(void);      // 更新超时/闪烁状态（建议放 10ms 任务中）
// 批量更新：在一次业务动作中连续改动多个显示/指示灯状态，
// 只在 batch_end 时重建一次「仅点亮槽位」队列，避免局部亮度抖动
void seg_display_batch_begin(void);
void seg_display_batch_end(void);
/** 刷新「仅点亮槽位」队列表（在直接改 blue_led 等结构体后调用，避免 ISR 队列滞后） */
void seg_display_scan_slots_rebuild(void);
void seg_display_touch_trigger(void);       // 显示触摸触发函数（60秒自动熄灭）
void seg_display_touch_off(void);           // 显示触摸关闭函数
void orange_led_touch_off(void);            // 橙色指示灯触摸关闭函数
void orange_led_temp_trigger(void);         // 橙色指示灯高低温触发函数
void orange_led_touch_trigger(void);        // 橙色指示灯轻触触发函数
void white_led_touch_trigger(void);         // 白色指示灯触摸触发函数
void white_led_touch_off(void);             // 白色指示灯触摸关闭函数
void seg_display_state_update(void);




#endif // __SEG_DISPLAY_H__

