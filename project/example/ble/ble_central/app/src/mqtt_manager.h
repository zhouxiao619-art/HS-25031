/*!
 * \file      mqtt_manager.h
 *
 * \brief     MQTT管理模块头文件 - 基于4G网络连接的MQTT通信
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

#ifndef __MQTT_MANAGER_H__
#define __MQTT_MANAGER_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xc6xxx.h"
#include "uart_driver.h"
#include "4g_manager.h"
#include "mqtt_config.h"
#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
                                    Macros
 -------------------------------------------------------------------------------------*/
#define MQTT_RESPONSE_BUFFER_SIZE   256                 // AT响应缓冲区大小
#define MQTT_CMD_BUFFER_SIZE        128                 // AT命令缓冲区大小

/*------------------------------------------------------------------------------------
                                    TypeDef
 -------------------------------------------------------------------------------------*/

/**
 * @brief MQTT连接状态枚举
 */
typedef enum {
    MQTT_STATE_IDLE = 0,              // 空闲状态
    MQTT_STATE_CONNECTING,            // MQTT连接中
    MQTT_STATE_CONNECTED,             // MQTT已连接
    MQTT_STATE_SUBSCRIBING,           // 订阅中
    MQTT_STATE_READY,                 // 就绪（可发布/接收消息）
    MQTT_STATE_DISCONNECTING,         // 断开连接中
    MQTT_STATE_ERROR,                 // 错误状态
    MQTT_STATE_RECONNECTING           // 重连中
} mqtt_state_t;

/**
 * @brief MQTT事件类型枚举
 */
typedef enum {
    MQTT_EVENT_CONNECTED,             // MQTT连接成功
    MQTT_EVENT_DISCONNECTED,           // MQTT断开连接
    MQTT_EVENT_MESSAGE_RECEIVED,       // 收到消息
    MQTT_EVENT_PUBLISH_SUCCESS,        // 发布成功
    MQTT_EVENT_PUBLISH_FAILED,         // 发布失败
    MQTT_EVENT_ERROR                   // 错误事件
} mqtt_event_t;

/**
 * @brief MQTT消息结构体
 */
typedef struct {
    char topic[64];                   // 主题
    uint8_t qos;                       // QoS等级
    uint8_t payload[128];              // 消息载荷
    uint16_t payload_len;              // 载荷长度
} mqtt_message_t;

/**
 * @brief MQTT管理器结构体
 */
typedef struct {
    mqtt_state_t state;                // 当前状态
    uint8_t client_id;                  // 客户端ID（1-255）
    bool is_connected;                  // 连接状态标志
    uint32_t last_report_time;          // 上次上报时间（tick）
    uint8_t reconnect_count;            // 重连计数
    uint32_t last_at_time;               // 上次AT指令时间
    bool waiting_response;              // 等待响应标志
    char response_buffer[MQTT_RESPONSE_BUFFER_SIZE];  // 响应缓冲区
    uint16_t response_len;              // 响应长度
    uint8_t publish_fail_count;         // 发布失败计数（连续失败次数）
    uint32_t last_publish_time;        // 上次发布尝试时间（tick，用于超时判断）
    bool publish_waiting_response;      // 是否正在等待发布响应
} mqtt_manager_t;

/**
 * @brief MQTT事件回调函数类型
 */
typedef void (*mqtt_event_callback_t)(mqtt_event_t event, void *data);

/*------------------------------------------------------------------------------------
                                 Global Variables
 -------------------------------------------------------------------------------------*/
extern mqtt_manager_t g_mqtt_manager;

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 初始化MQTT管理器
 * @param callback 事件回调函数（可为NULL）
 * @return void
 */
void mqtt_manager_init(mqtt_event_callback_t callback);

/**
 * @brief MQTT管理器主循环处理函数（需在主循环中定期调用）
 * @return void
 */
void mqtt_manager_process(void);

/**
 * @brief 启动MQTT连接流程（需要4G网络已连接）
 * @return true: 启动成功, false: 启动失败（4G未连接）
 */
bool mqtt_manager_connect(void);

/**
 * @brief 断开MQTT连接
 * @return void
 */
void mqtt_manager_disconnect(void);

/**
 * @brief 发布MQTT消息
 * @param topic 主题
 * @param qos QoS等级（0-2）
 * @param retain 保留标志
 * @param payload 消息载荷
 * @param payload_len 载荷长度
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish(const char *topic, uint8_t qos, uint8_t retain, 
                          const uint8_t *payload, uint16_t payload_len);

/**
 * @brief 订阅MQTT主题
 * @param topic 主题
 * @param qos QoS等级（0-2）
 * @return true: 订阅成功, false: 订阅失败
 */
bool mqtt_manager_subscribe(const char *topic, uint8_t qos);

/**
 * @brief 取消订阅MQTT主题
 * @param topic 主题
 * @return true: 取消订阅成功, false: 失败
 */
bool mqtt_manager_unsubscribe(const char *topic);

/**
 * @brief 获取MQTT连接状态
 * @return true: 已连接, false: 未连接
 */
bool mqtt_manager_is_connected(void);

/**
 * @brief 获取MQTT当前状态
 * @return mqtt_state_t 当前状态
 */
mqtt_state_t mqtt_manager_get_state(void);

/**
 * @brief 发布设备状态（定时上报：温度、电量等）
 * @param temperature 温度值
 * @param rx_battery RX电量（0-100）
 * @param tx_battery TX电量（0-100）
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_device_info(float temperature, uint8_t rx_battery, uint8_t tx_battery);

/**
 * @brief 发布设备状态（通用接口）
 * @param status 状态数据（JSON格式字符串）
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_status(const char *status);

/**
 * @brief 发布报警状态（设备主动上报报警状态）
 * @param alarm_state 报警状态（true=报警中，false=正常）
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_alarm_state(bool alarm_state);

/**
 * @brief 处理接收到的MQTT消息（内部调用）
 * @param message 消息结构体指针
 * @return void
 */
void mqtt_manager_handle_message(mqtt_message_t *message);

/**
 * @brief 更新MQTT主题（根据client_id动态生成）
 * @return void
 */
void mqtt_update_topics(void);

#ifdef __cplusplus
}
#endif

#endif /* __MQTT_MANAGER_H__ */

