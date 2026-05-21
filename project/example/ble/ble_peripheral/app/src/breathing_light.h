#ifndef BREATHING_LIGHT_H
#define BREATHING_LIGHT_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 呼吸灯模式枚举
 */
typedef enum {
    BREATHING_MODE_OFF = 0,           // 熄灭模式
    BREATHING_MODE_BREATH = 1,        // 呼吸模式（约3秒后自动灭）
    BREATHING_MODE_ON = 2,            // 常亮模式
    BREATHING_MODE_BLINK = 3,         // 闪烁模式（持续闪）
    BREATHING_MODE_BREATH_FOREVER = 4,// 一直呼吸模式
    BREATHING_MODE_BLINK_3 = 5        // 只闪烁三次后熄灭
} breathing_light_mode_t;

/**
 * @brief 初始化呼吸灯
 * @param breath_time_ms 单次呼吸时间（毫秒）
 */
void breathing_light_init(uint16_t breath_time_ms);

/**
 * @brief 更新呼吸灯状态
 */
void breathing_light_update(void);

/**
 * @brief 停止呼吸灯
 */
void breathing_light_stop(void);

/**
 * @brief 恢复呼吸灯
 */
void breathing_light_resume(void);

/**
 * @brief 设置呼吸灯模式
 * @param mode 呼吸灯模式
 */
void breathing_light_set_mode(breathing_light_mode_t mode);

/**
 * @brief 设置 BLINK 模式半周期（breathing_light_update 每 50ms 调用一次）
 * @param half_period_ticks 半周期 tick 数，如 20=1s，10=0.5s
 */
void breathing_light_set_blink_half_period_ticks(uint8_t half_period_ticks);

/**
 * @brief 低电持续闪烁锁
 * @details 开启后，将忽略除 BREATHING_MODE_BLINK 以外的模式切换请求，
 *          防止被 RF 消息/连接状态等逻辑覆盖低电持续闪烁。
 * @param enable true=开启锁，false=关闭锁
 */
void breathing_light_set_low_battery_lock(bool enable);

/**
 * @brief 获取呼吸灯当前模式
 * @return 当前呼吸灯模式
 */
breathing_light_mode_t breathing_light_get_mode(void);

/**
 * @brief 连接状态提示灯初始化（使用 SWD 引脚(GPIO_13) 作为 GPIO 输出）
 * @note 仅支持常亮/关闭两种状态
 */
void breathing_light_conn_led_init(void);

/**
 * @brief 设置连接状态提示灯
 * @param on true=常亮，false=关闭
 */
void breathing_light_conn_led_set(bool on);

/**
 * @brief 按连接状态更新灯光（支持开机三闪期间延迟生效）
 * @param connected true=已连接（GPIO1亮, SWD灭），false=未连接（GPIO1灭, SWD亮）
 */
void breathing_light_apply_connection_state(bool connected);

/**
 * @brief 清除三闪期间缓存的连接状态
 */
void breathing_light_clear_connection_state_pending(void);

#endif /* BREATHING_LIGHT_H */
