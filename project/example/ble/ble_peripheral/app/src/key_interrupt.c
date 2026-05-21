/**
 ******************************************************************************
 * @file    key_interrupt.c
 * @author  XinChip
 * @brief   按键中断驱动实现
 ******************************************************************************
 */

#include "key_interrupt.h"
#include "rwip_config.h"
#include "xc_drv_gpio.h"
#include <string.h>

/*============================================================================*
 *                              私有定义
 *============================================================================*/
#define KEY_PRESSED         GPIO_PIN_RESET  // 按键按下电平（常见：上拉输入，按下接地）
#define KEY_RELEASED        GPIO_PIN_SET    // 按键释放电平

/*============================================================================*
 *                              私有变量
 *============================================================================*/
// 使用 volatile 防止编译器优化，并添加内存对齐
static volatile struct {
    uint32_t            magic_start;        // 魔术字（用于检测内存破坏）0xDEADBEEF
    uint8_t             pin;                // GPIO引脚号
    uint8_t             padding1[3];        // 字节对齐
    uint32_t            debounce_cnt;       // 防抖计数器
    uint32_t            timeout_cnt;        // 超时计数器
    bool                waiting_second;     // 保留（未使用）
    bool                debouncing;         // 正在防抖
    bool                holding;            // 按下后持续检测
    bool                long_fired;         // 本次按下已触发长按
    uint16_t            hold_ticks;         // 按住计数（× KEY_INT_PROCESS_MS）
    uint8_t             padding2;           // 字节对齐
    KeyIntCallback_t    callback;           // 事件回调函数
    uint32_t            magic_end;          // 魔术字（用于检测内存破坏）0xBEEFDEAD
} __attribute__((aligned(8))) g_key_int = {
    .magic_start = 0xDEADBEEF,
    .pin = 0,
    .debounce_cnt = 0,
    .timeout_cnt = 0,
    .waiting_second = false,
    .debouncing = false,
    .holding = false,
    .long_fired = false,
    .hold_ticks = 0,
    .callback = NULL,
    .magic_end = 0xBEEFDEAD
};

/*============================================================================*
 *                              私有函数
 *============================================================================*/

/**
 * @brief  读取按键原始电平
 */
static bool key_int_read_raw(void)
{
    return (xc_gpio_read_pin(g_key_int.pin) == KEY_PRESSED);
}

/**
 * @brief  触发按键事件
 */
static void key_int_trigger_event(KeyIntEventType_t event)
{
    if (g_key_int.callback != NULL) {
        g_key_int.callback(event);
    }
}

#define KEY_INT_LONG_PRESS_TICKS \
    (KEY_INT_LONG_PRESS_MS / KEY_INT_PROCESS_MS)

/*============================================================================*
 *                              公共函数
 *============================================================================*/

/**
 * @brief  初始化按键中断驱动
 */
int32_t Key_Int_Init(uint8_t gpio_pin)
{  
    // 初始化状态（不使用memset，手动初始化以保留魔术字）
    g_key_int.magic_start = 0xDEADBEEF;
    g_key_int.pin = gpio_pin;
    g_key_int.debounce_cnt = 0;
    g_key_int.timeout_cnt = 0;
    g_key_int.waiting_second = false;
    g_key_int.debouncing = false;
    g_key_int.holding = false;
    g_key_int.long_fired = false;
    g_key_int.hold_ticks = 0;
    g_key_int.callback = NULL;
    g_key_int.magic_end = 0xBEEFDEAD;
    
    // 配置GPIO为输入
    xc_gpio_direction_config(gpio_pin, GPIO_DIR_INPUT);
    
    // 配置GPIO中断
    GPIO_InitCfg_t GPIO_InitCfg = {0};
    GPIO_InitCfg.Pin = gpio_pin;
    GPIO_InitCfg.Mux = GPIO_Mux0;
    GPIO_InitCfg.FunSel = GPIO_Dx;
    GPIO_InitCfg.Pull = GPIO_PULLUP;
    GPIO_InitCfg.Dir = GPIO_DIR_INPUT;
    GPIO_InitCfg.Int = FAIL_EDGE_INT;  // 下降沿中断（按下触发）
    xc_gpio_init(&GPIO_InitCfg);
    
    // 配置GPIO中断优先级
 //   NVIC_SetPriority(GPIO_IRQn, 1);  // 设置较高优先级，确保按键中断能够及时响应
    // 使能GPIO中断
    NVIC_EnableIRQ(GPIO_IRQn);
    
    return 0;
}


// ... 读取和清除中断 ...
   
__RAM_CODE void gpio_intr_callback(uint64_t intr_sta)
{
#if (CONFIG_BT_WAKEUP_VIA_GPIO)
    {
        volatile uint32_t *reg = (volatile uint32_t *)(0x53022044);
        *reg = (*reg) | (1u << 14);
    }
#endif
    // 按键中断处理
    if (intr_sta & (1ULL << g_key_int.pin)) {
        // 抗干扰：立即读取当前按键引脚电平，过滤虚假中断
        uint32_t pin_level = xc_gpio_read_pin(g_key_int.pin);
        
        // 只有当引脚处于按下电平时才处理
        if (pin_level == KEY_PRESSED) {
            Key_Int_IRQHandler(g_key_int.pin);
        }
        // 否则丢弃（噪声引起的虚假中断）
    }
}		
		
		
/**
 * @brief  注册回调函数
 */
void Key_Int_SetCallback(KeyIntCallback_t callback)
{
    g_key_int.callback = callback;
}

/**
 * @brief  按键中断处理函数
 */
void Key_Int_IRQHandler(uint8_t gpio_num)
{
//	printf("Key_Int_IRQHandler-----------------------\n");
    // 检测内存破坏
    if (g_key_int.magic_start != 0xDEADBEEF || g_key_int.magic_end != 0xBEEFDEAD) {
        // 尝试恢复
		// printf 在中断里会拉长 ISR，不建议在这里打印
        Key_Int_Init(g_key_int.pin);
        return;
    }
    
	if (gpio_num != g_key_int.pin) {
		// printf 在中断里会拉长 ISR，不建议在这里打印
        return;  // 引脚不匹配
    }
    
    if (g_key_int.debouncing) {
		// printf 在中断里会拉长 ISR，不建议在这里打印
        return;  // 正在防抖
    }

    /* 已处于按下周期内：忽略长按过程中的抖动/重复下降沿，避免清零 long_fired */
    if (g_key_int.holding) {
        return;
    }
    
    // 抗干扰：连续读取3次，确保电平稳定
 /*   uint32_t level1 = xc_gpio_read_pin(g_key_int.pin);
    for(volatile int i=0; i<10; i++);  // 短暂延迟
    uint32_t level2 = xc_gpio_read_pin(g_key_int.pin);
    for(volatile int i=0; i<10; i++);
    uint32_t level3 = xc_gpio_read_pin(g_key_int.pin);
*/    
    g_key_int.debouncing = true;
    g_key_int.debounce_cnt = KEY_INT_DEBOUNCE_MS;
    g_key_int.holding = true;
    g_key_int.hold_ticks = 0;
    g_key_int.long_fired = false;
}

/**
 * @brief  按键处理函数
 */
void Key_Int_Process(void)
{
    // 检测内存破坏
    if (g_key_int.magic_start != 0xDEADBEEF || g_key_int.magic_end != 0xBEEFDEAD) {
        Key_Int_Init(g_key_int.pin);
        return;
    }
    
    // 防抖只做“屏蔽重复中断”的计时，不再二次确认电平
    if (g_key_int.debouncing) {
        if (g_key_int.debounce_cnt > 0) {
            g_key_int.debounce_cnt--;
        } else {
            g_key_int.debouncing = false;
        }
    }

    if (g_key_int.holding && !g_key_int.debouncing) {
        if (key_int_read_raw()) {
            if (g_key_int.hold_ticks < 0xFFFF) {
                g_key_int.hold_ticks++;
            }
            if (!g_key_int.long_fired &&
                g_key_int.hold_ticks >= KEY_INT_LONG_PRESS_TICKS) {
                g_key_int.long_fired = true;
                key_int_trigger_event(KEY_INT_EVENT_LONG_PRESS);
            }
        } else {
            /* 已触发长按，或按住时间已达长按阈值：松开不再报单击 */
            if (!g_key_int.long_fired &&
                g_key_int.hold_ticks < KEY_INT_LONG_PRESS_TICKS) {
                key_int_trigger_event(KEY_INT_EVENT_FIRST_CLICK);
            }
            g_key_int.holding = false;
            g_key_int.long_fired = false;
            g_key_int.hold_ticks = 0;
        }
    }

    // 超时处理（双击功能已禁用，注释掉）
    // if (g_key_int.waiting_second && g_key_int.timeout_cnt > 0) {
    //     g_key_int.timeout_cnt--;
    //     if (g_key_int.timeout_cnt == 0) {
    //         g_key_int.waiting_second = false;
    //     }
    // }
}

/**
 * @brief  复位按键状态
 */
void Key_Int_Reset(void)
{
    g_key_int.waiting_second = false;
    g_key_int.timeout_cnt = 0;
    g_key_int.debounce_cnt = 0;
    g_key_int.debouncing = false;
    g_key_int.holding = false;
    g_key_int.long_fired = false;
    g_key_int.hold_ticks = 0;
}

/**
 * @brief  检测并修复内存破坏
 */
int32_t Key_Int_Check_Memory(void)
{
    if (g_key_int.magic_start != 0xDEADBEEF || g_key_int.magic_end != 0xBEEFDEAD) {
        // 恢复结构体
        Key_Int_Init(g_key_int.pin);
        return -1;
    }
    return 0;
}

/******************************* END OF FILE **********************************/


