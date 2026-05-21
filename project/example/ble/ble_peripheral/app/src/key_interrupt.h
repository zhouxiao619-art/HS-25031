/**
 ******************************************************************************
 * @file    key_interrupt.h
 * @author  XinChip
 * @brief   按键中断驱动 - 第一次点击和1分钟内二次点击检测
 ******************************************************************************
 */

#ifndef _KEY_INTERRUPT_H_
#define _KEY_INTERRUPT_H_

#include <stdint.h>
#include <stdbool.h>

/*============================================================================*
 *                              配置参数
 *============================================================================*/
#define KEY_INT_PIN             27       // 按键GPIO引脚号
#define KEY_INT_DEBOUNCE_MS     5     // 防抖计数（Key_Int_Process 每 10ms 减 1）
#define KEY_INT_PROCESS_MS      10    // Key_Int_Process 调用周期（毫秒）
#define KEY_INT_LONG_PRESS_MS   1500  // 长按阈值（毫秒）
#define KEY_INT_TIMEOUT_SEC     6     // 二次点击超时（秒）*10

/*============================================================================*
 *                              事件类型
 *============================================================================*/
typedef enum {
    KEY_INT_EVENT_NONE = 0,             // 无事件
    KEY_INT_EVENT_FIRST_CLICK,          // 短按释放
    KEY_INT_EVENT_SECOND_CLICK,         // 1分钟内的第二次点击事件
    KEY_INT_EVENT_LONG_PRESS,           // 长按（用于 MAC 配对请求）
} KeyIntEventType_t;

/*============================================================================*
 *                              回调函数类型
 *============================================================================*/
typedef void (*KeyIntCallback_t)(KeyIntEventType_t event);

/*============================================================================*
 *                              API函数
 *============================================================================*/

/**
 * @brief  初始化按键中断驱动
 * @param  gpio_pin: GPIO引脚号
 * @retval 0: 成功, -1: 失败
 */
int32_t Key_Int_Init(uint8_t gpio_pin);

/**
 * @brief  注册按键事件回调函数
 * @param  callback: 回调函数指针
 */
void Key_Int_SetCallback(KeyIntCallback_t callback);

/**
 * @brief  按键处理函数（在main循环中调用）
 */
void Key_Int_Process(void);

/**
 * @brief  按键中断处理函数（在GPIO中断中调用）
 * @param  gpio_num: 触发中断的GPIO号
 */
void Key_Int_IRQHandler(uint8_t gpio_num);

/**
 * @brief  复位按键状态
 */
void Key_Int_Reset(void);

/**
 * @brief  检测并修复内存破坏
 * @retval 0: 正常, -1: 检测到内存破坏
 */
int32_t Key_Int_Check_Memory(void);

void callback(KeyIntEventType_t event);
#endif /* _KEY_INTERRUPT_H_ */

