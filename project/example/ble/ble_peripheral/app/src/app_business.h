/**
 ****************************************************************************************
 *
 * @file app_business.h
 *
 * @brief 业务任务管理头文件
 *
 * 该文件定义了业务任务的周期、函数声明和初始化接口
 *
 ****************************************************************************************
 */

#ifndef _APP_BUSINESS_H_
#define _APP_BUSINESS_H_

#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
 * 业务任务周期定义
 *------------------------------------------------------------------------------------*/
#define BUSINESS_TASK_PERIOD_1S     1000   // 1秒周期任务
#define BUSINESS_TASK_PERIOD_500MS  500    // 500毫秒周期任务
#define BUSINESS_TASK_PERIOD_100MS  100    // 100毫秒周期任务

/*------------------------------------------------------------------------------------
 * 函数声明
 *------------------------------------------------------------------------------------*/

/**
 * @brief 初始化业务任务系统
 * @return 0 成功，-1 失败
 */
int app_business_init(void);

/**
 * @brief 启动业务任务调度
 */
void app_business_start(void);

/**
 * @brief 执行业务任务调度
 * @note 在主循环中调用
 */
void app_business_task_exec(void);


/**
 * @brief 蓝牙定时上传数据任务
 * @note 定时上传电量、使用状态、血氧等数据（蓝牙连接状态除外）
 */
void business_task_ble_periodic_upload(void);

/**
 * @brief 蓝牙发送通知接口
 * @note 该函数用于发送定时上传的数据到手机APP
 *       后期在此函数中填充具体的数据内容
 * @return 0 成功，非0 失败
 */
int ble_periodic_upload_send(void);

/**
 * @brief UART数据读取任务
 * @note 定期检查UART接收缓冲区，读取完整的数据包并处理
 */
void business_task_uart_read(void);

/**
 * @brief 按键扫描任务
 * @note 每10ms执行一次，扫描两个按键的状态并处理事件
 */
void business_task_button_scan(void);

/**
 * @brief LVGL任务处理
 * @note 每5ms执行一次，处理LVGL的定时器、动画和刷新
 */
void business_task_lvgl_handler(void);

/**
 * @brief 雾化任务处理
 * @note 每100ms执行一次，处理雾化任务的自动循环逻辑
 */
void business_task_atomizer(void);

/**
 * @brief 富氧任务处理
 * @note 每100ms执行一次，处理富氧功能的运行、暂停和自动关机逻辑
 */
void business_task_oxygen_enrichment(void);

/**
 * @brief LED更新任务
 * @note 每100ms执行一次，用于更新LED呼吸效果
 */
void business_task_led_update(void);

/**
 * @brief GNSS自动启动任务
 * @note 每100ms执行一次，处理GNSS自动启动逻辑和位置信息读取
 */
void business_task_gnss_auto_start(void);

/**
 * @brief UI界面延迟切换任务
 * @note 每100ms执行一次，处理启动界面3秒延迟切换和关机界面3秒延迟关闭
 */
void business_task_ui_screen_delay(void);

/**
 * @brief 获取当前氧气富集时间
 * @return 当前氧气富集时间（10, 30, 或 60 分钟）
 */
uint8_t app_business_get_oxygen_time(void);

/**
 * @brief 设置氧气富集时间（供APP调用）
 * @param time_minutes 氧气富集时间（单位：分钟），有效值：10, 30, 60
 * @return 0 成功，-1 失败（参数无效）
 * @note 如果富氧任务正在运行，新设置的时间将在下次启动时生效
 */
int app_business_set_oxygen_time(uint8_t time_minutes);

/** 根据 CMD1 模式值(0/1/2/3)同步本地马达/RGB 及单击档位索引 */
void app_vibe_sync_from_ble_mode(uint8_t mode);

extern volatile bool g_app_standby_mode;

extern volatile bool g_app_vibe_key_enabled;

void app_ble_refresh_service_state(void);

void app_ble_vibe_on_waiting(void);

void app_ble_vibe_on_link_ready(void);

void app_ble_pairing_indication_start(void);

void app_ble_pairing_indication_stop(void);

bool app_ble_pairing_indication_active(void);

extern volatile bool s_lights_only_mode;

#endif /* _APP_BUSINESS_H_ */
