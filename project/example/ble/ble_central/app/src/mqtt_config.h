/*!
 * \file      mqtt_config.h
 *
 * \brief     MQTT配置参数头文件
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

#ifndef __MQTT_CONFIG_H__
#define __MQTT_CONFIG_H__

#ifdef __cplusplus
extern "C" {
#endif

/*------------------------------------------------------------------------------------
                                    Macros
 -------------------------------------------------------------------------------------*/

// MQTT服务器配置
#define MQTT_SERVER_URL        "47.121.26.115"    // MQTT服务器地址（域名或IP）
#define MQTT_SERVER_PORT       1883                       // MQTT服务器端口（1883非加密，8883 TLS）
#define MQTT_CLIENT_ID_DEFAULT "RX_DEVICE_001"           // MQTT客户端ID默认值
#define MQTT_USERNAME          "thermo001"               // MQTT用户名
#define MQTT_PASSWORD          "123456"           // MQTT密码

// MQTT客户端ID全局变量（动态更新为4G模块SN）
extern char g_mqtt_client_id[32];
#define MQTT_CLIENT_ID g_mqtt_client_id

// MQTT连接参数
#define MQTT_CLEAN_SESSION     0                         // 清理会话标志（0=保留会话，1=清理会话）
#define MQTT_KEEP_ALIVE        60                        // 保活时间（秒）

// MQTT主题配置（动态生成，使用MQTT_CLIENT_ID）
// 主题全局变量（在mqtt_manager.c中定义）
extern char g_mqtt_topic_status[64];      // 状态定时上报主题（设备发布：温度、电量等）
extern char g_mqtt_topic_cmd_down[64];    // 命令下发主题（服务器下发：报警范围设置等）
extern char g_mqtt_topic_alarm[64];       // 报警状态主题（双向通信：设备上报报警状态，服务器下发报警控制）
extern char g_mqtt_topic_low_alarm_set[64]; // 低温报警设置主题（服务器下发：低温报警开关）
extern char g_mqtt_will_topic[64];        // Will主题

// 主题宏定义（兼容性，实际使用全局变量）
#define MQTT_TOPIC_STATUS      g_mqtt_topic_status
#define MQTT_TOPIC_CMD_DOWN    g_mqtt_topic_cmd_down
#define MQTT_TOPIC_ALARM       g_mqtt_topic_alarm
#define MQTT_TOPIC_LOW_ALARM_SET g_mqtt_topic_low_alarm_set
#define MQTT_WILL_TOPIC        g_mqtt_will_topic

// MQTT QoS配置
#define MQTT_QOS_STATUS        1                         // 状态上报QoS（0=最多一次，1=至少一次，2=仅一次）
#define MQTT_QOS_CMD           1                         // 命令接收QoS
#define MQTT_QOS_ALARM         1                         // 报警状态QoS

// MQTT超时配置（单位：秒）
#define MQTT_AT_TIMEOUT         10                       // AT指令响应超时
#define MQTT_CONNECT_TIMEOUT    30                       // MQTT连接超时
#define MQTT_PUBLISH_TIMEOUT    5                        // 发布超时

// 重连配置
#define MQTT_RECONNECT_DELAY    5                        // 重连延迟（秒）
#define MQTT_MAX_RECONNECT      3                        // 最大重连次数

// 定时上报配置
#define MQTT_REPORT_INTERVAL    60                       // 温度上报间隔（秒）

// MQTT Will消息配置（可选）
#define MQTT_WILL_ENABLE        1                        // 是否启用Will消息
// MQTT_WILL_TOPIC 使用全局变量 g_mqtt_will_topic（已在上面定义）
#define MQTT_WILL_QOS           1                        // Will QoS
#define MQTT_WILL_RETAIN        0                        // Will保留标志
#define MQTT_WILL_MESSAGE       "Device offline"        // Will消息内容

#ifdef __cplusplus
}
#endif

#endif /* __MQTT_CONFIG_H__ */

