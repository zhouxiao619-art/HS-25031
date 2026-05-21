/*!
 * \file      mqtt_manager.c
 *
 * \brief     MQTT管理模块实现文件
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "mqtt_manager.h"
#include "uart_driver.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "app_business.h"
extern volatile uint16_t tick;  // scheduler.c：TIMER1 每 10ms +1

/*------------------------------------------------------------------------------------
                                 Global Variables
 -------------------------------------------------------------------------------------*/
mqtt_manager_t g_mqtt_manager = {0};
static mqtt_event_callback_t g_event_callback = NULL;
char g_mqtt_client_id[32] = MQTT_CLIENT_ID_DEFAULT;  // MQTT客户端ID（初始化为默认值，获取SN后更新）

// 连接流程标志（移到全局作用域，方便在重启4G时重置）
static bool g_user_info_set = false;  // 用户信息是否已设置
static bool g_will_set = false;        // Will消息是否已设置

// MQTT主题全局变量（动态生成）
char g_mqtt_topic_status[64] = "device/RX_DEVICE_001/status";      // 状态定时上报主题（设备发布）
char g_mqtt_topic_cmd_down[64] = "device/RX_DEVICE_001/cmd";      // 命令下发主题（服务器下发）
char g_mqtt_topic_alarm[64] = "device/RX_DEVICE_001/alarm";       // 报警状态主题（双向通信）
char g_mqtt_topic_low_alarm_set[64] = "device/RX_DEVICE_001/alarm_low_set"; // 低温报警设置主题（服务器下发）
char g_mqtt_will_topic[64] = "device/RX_DEVICE_001/will";         // Will主题

/*------------------------------------------------------------------------------------
                                 Private Variables
 -------------------------------------------------------------------------------------*/
static char g_at_cmd_buffer[MQTT_CMD_BUFFER_SIZE];
static const char *g_current_at_cmd = NULL;  // 当前正在执行的AT命令
static uint32_t g_at_timeout_start = 0;
static uint32_t g_at_timeout_ms = 10000;  // 当前AT命令的超时时间（毫秒），默认10秒
static int g_at_response_result = 0;  // 0=无响应, 1=OK, -1=ERROR
static uint32_t g_error_time = 0;      // 错误发生时间
static mqtt_state_t g_last_error_state = MQTT_STATE_IDLE;  // 发生错误前的状态
static bool g_max_retry_reached = false;  // 是否已达到最大重试次数
static uint32_t g_last_g4_restart_time = 0;  // 上次重启4G的时间（tick）
static uint32_t g_pending_restart_time = 0;  // 待重启时间（tick，0表示不需要重启）
static bool g_restart_pending = false;  // 是否有待重启请求

// 订阅主题列表结构
typedef struct {
    const char *topic;
    uint8_t qos;
    bool subscribed;  // 订阅状态标志，防止重复订阅
} mqtt_subscribe_item_t;

// TX电量平滑处理相关变量（用于上传前的平滑处理）
#define TX_BATTERY_SMOOTH_THRESHOLD 3  // TX电量变化阈值（%），超过此值才允许反向变化
#define TX_BATTERY_MAX_DROP_PER_UPDATE 2  // 每次更新允许的最大下降幅度（%），防止突然大幅下降
static uint8_t g_last_smooth_tx_battery = 0;  // 上次平滑后的TX电量值（初始为0，表示未收到有效值）
static bool g_tx_battery_valid = false;  // TX电量是否已收到有效值
static int8_t g_tx_battery_trend = 0;  // TX电量变化趋势：>0表示上升，<0表示下降，=0表示稳定

// 发布状态机枚举
typedef enum {
    PUBLISH_STATE_IDLE = 0,        // 空闲状态
    PUBLISH_STATE_WAIT_PROMPT,     // 等待">"提示
    PUBLISH_STATE_SEND_PAYLOAD,    // 发送payload
    PUBLISH_STATE_WAIT_RESPONSE    // 等待+MQTTPUB响应
} mqtt_publish_state_t;

// 发布状态机相关变量（非阻塞发布）
static mqtt_publish_state_t g_publish_state = PUBLISH_STATE_IDLE;
static char g_publish_topic[64];           // 待发布的主题
static uint8_t g_publish_qos;               // 待发布的QoS
static uint8_t g_publish_retain;            // 待发布的retain标志
static uint8_t g_publish_payload[256];      // 待发布的payload缓冲区
static uint16_t g_publish_payload_len;      // payload长度
static uint32_t g_publish_wait_start = 0;   // 等待开始时间（tick）

// 需要订阅的主题列表（统一管理所有订阅主题）
static mqtt_subscribe_item_t g_subscribe_list[] = {
    {MQTT_TOPIC_CMD_DOWN, MQTT_QOS_CMD, false},  // 命令下发主题（服务器下发报警范围设置等命令）
    {MQTT_TOPIC_ALARM, MQTT_QOS_CMD, false},     // 报警状态主题（服务器下发报警控制命令）
    {MQTT_TOPIC_LOW_ALARM_SET, MQTT_QOS_CMD, false}, // 低温报警设置主题（服务器下发低温报警开关）
    // 可以在这里添加更多需要订阅的主题
    // {"device/RX_DEVICE_001/other", 1, false},
};

#define MQTT_SUBSCRIBE_LIST_SIZE  (sizeof(g_subscribe_list) / sizeof(g_subscribe_list[0]))

/*------------------------------------------------------------------------------------
                                 Private Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 发送AT指令并等待响应（异步方式）
 * @param cmd AT指令字符串
 * @param timeout_ms 超时时间（毫秒）
 * @param response 响应缓冲区（可为NULL）
 * @param response_size 缓冲区大小
 * @return void
 */
static void mqtt_send_at_cmd_async(const char *cmd, uint32_t timeout_ms, 
                                    char *response, uint16_t response_size)
{
    if (cmd == NULL) {
        return;
    }
    
    // 清空接收缓冲区，确保没有残留数据
    uart_driver_flush_rx();
    
    // 清空响应缓冲区
    if (response && response_size > 0) {
        memset(response, 0, response_size);
    }
    
    // 保存当前AT命令，用于特殊响应处理
    g_current_at_cmd = cmd;
    
    // 发送AT指令
    // printf("Sending MQTT AT command: %s\r\n", cmd);
    uart_driver_send_string(cmd);
    uart_driver_send_string("\r\n");
    
    // 记录发送时间和超时时间
    g_at_timeout_start = tick * 10;  // tick单位是10ms，转换为ms
    g_at_timeout_ms = timeout_ms;  // 保存超时时间
    g_at_response_result = 0;
    g_mqtt_manager.waiting_response = true;
    g_mqtt_manager.last_at_time = tick;
}

/**
 * @brief 检查AT指令响应
 * @param response 响应缓冲区
 * @param response_size 缓冲区大小
 * @return 0: 未收到响应, 1: 收到OK, -1: 收到ERROR
 */
static int mqtt_check_at_response(char *response, uint16_t response_size)
{
    if (!g_mqtt_manager.waiting_response) {
        return 0;
    }
    
    // 检查超时（处理tick溢出情况，tick是uint16_t，最大60000）
    uint32_t current_ms = (uint32_t)tick * 10;  // tick单位是10ms，转换为ms
    uint32_t elapsed_ms;
    
    if (current_ms >= g_at_timeout_start) {
        elapsed_ms = current_ms - g_at_timeout_start;
    } else {
        // tick溢出回绕，计算实际经过的时间
        // tick最大60000，所以最大ms是600000
        elapsed_ms = (600000 - g_at_timeout_start) + current_ms;
    }
    
    if (elapsed_ms > g_at_timeout_ms) {  // 使用保存的超时时间
        // printf("MQTT AT command timeout after %d ms (timeout=%d ms)\r\n", elapsed_ms, g_at_timeout_ms);
        g_mqtt_manager.waiting_response = false;
        
        // 如果是发布命令超时，增加失败计数
        if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTPUB") != NULL) {
            g_mqtt_manager.publish_fail_count++;
            g_mqtt_manager.publish_waiting_response = false;
            g_mqtt_manager.last_publish_time = 0;
            // printf("MQTT AT+MQTTPUB: timeout, fail count: %d\r\n", g_mqtt_manager.publish_fail_count);
            if (g_event_callback) {
                g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
            }
            
            // 检查是否达到3次失败（只在第一次达到时设置重启时间）
            if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                // 设置60秒后重启4G（只在第一次达到3次失败时设置）
                uint32_t current_tick = tick;
                if (current_tick + 6000 >= 60000) {
                    // 处理tick溢出
                    g_pending_restart_time = (current_tick + 6000) - 60000;
                } else {
                    g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                }
                g_restart_pending = true;
            }
        }
        
        return -1;
    }
    
    // 检查是否有数据接收完成
    if (uart_driver_is_receive_complete()) {
        uint8_t rx_data[256];
        uint16_t len = uart_driver_receive_data(rx_data, sizeof(rx_data));
        
        if (len > 0) {
            // 确保字符串以\0结尾
            if (len >= sizeof(rx_data)) {
                len = sizeof(rx_data) - 1;
            }
            rx_data[len] = '\0';
            
            // 打印原始数据（显示不可打印字符，只打印前64字节）
            // printf("mqtt_receive_data[%d]: ", len);
/*            uint16_t print_len = (len > 64) ? 64 : len;  // 最多打印64字节
            for (uint16_t i = 0; i < print_len; i++) {
                if (rx_data[i] >= 32 && rx_data[i] < 127) {
                     printf("%c", rx_data[i]);
                } else if (rx_data[i] == '\r') {
                     printf("\\r");
                } else if (rx_data[i] == '\n') {
                     printf("\\n");
                } else {
                    printf("[0x%02X]", rx_data[i]);
                }
            }
*/            if (len > 64) {
                // printf("...");
            }
            // printf("\r\n");
            
            // 复制响应数据（跳过前面的0x00字节，确保字符串函数能正常工作）
            if (response && response_size > 0) {
                // 找到第一个非0x00字节的位置
                uint16_t start_idx = 0;
                for (uint16_t i = 0; i < len; i++) {
                    if (rx_data[i] != 0x00) {
                        start_idx = i;
                        break;
                    }
                }
                
                // 计算实际可复制的长度
                uint16_t valid_len = len - start_idx;
                uint16_t copy_len = (valid_len < response_size - 1) ? valid_len : response_size - 1;
                
                // 复制有效数据（跳过0x00）
                memcpy(response, &rx_data[start_idx], copy_len);
                response[copy_len] = '\0';
            }
            
            // 检查数据是否有效（不全为0x00）
            bool has_valid_data = false;
            for (uint16_t i = 0; i < len; i++) {
                if (rx_data[i] != 0x00) {
                    has_valid_data = true;
                    break;
                }
            }
            
            if (!has_valid_data) {
                // 数据全为0x00，可能是缓冲区未清空或串口问题
                uart_driver_flush_rx();
                return 0;  // 继续等待有效响应
            }
            
            // 检查响应内容（在原始数据中搜索，包含不可打印字符）
            // 直接在整个数据缓冲区中搜索，不依赖字符串函数
            bool found_ok = false;
            bool found_error = false;
            
            for (uint16_t i = 0; i < len - 1; i++) {
                // 跳过0x00字节
                if (rx_data[i] == 0x00) {
                    continue;
                }
                
                // 检查 "OK"（可能前后有换行符）
                if ((rx_data[i] == 'O' || rx_data[i] == 'o') && 
                    (rx_data[i+1] == 'K' || rx_data[i+1] == 'k')) {
                    found_ok = true;
                    break;
                }
                // 检查 "ERROR"（可能前后有换行符）
                if (i < len - 4) {
                    if ((rx_data[i] == 'E' || rx_data[i] == 'e') &&
                        (rx_data[i+1] == 'R' || rx_data[i+1] == 'r') &&
                        (rx_data[i+2] == 'R' || rx_data[i+2] == 'r') &&
                        (rx_data[i+3] == 'O' || rx_data[i+3] == 'o') &&
                        (rx_data[i+4] == 'R' || rx_data[i+4] == 'r')) {
                        found_error = true;
                        break;
                    }
                }
            }
            
            if (found_ok) {
                // 检查是否是AT+MQTTOPEN命令，需要等待+MQTTOPEN:响应
                if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTOPEN") != NULL) {
                    // 对于AT+MQTTOPEN命令，需要继续等待+MQTTOPEN:响应
                    if (strstr((const char *)rx_data, "+MQTTOPEN:") == NULL) {
                        // 还没有收到+MQTTOPEN:响应，继续等待
                        // printf("MQTT AT+MQTTOPEN command received OK, waiting for +MQTTOPEN: response...\r\n");
                        // 不清空接收缓冲区，继续等待完整响应
                        return 0;
                    }
                    // 已经收到+MQTTOPEN:响应，可以处理
                }
                // 检查是否是AT+MQTTSUB命令，需要等待+MQTTSUB:响应
                else if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTSUB") != NULL) {
                    // 对于AT+MQTTSUB命令，需要继续等待+MQTTSUB:响应
                    if (strstr((const char *)rx_data, "+MQTTSUB:") == NULL) {
                        // 还没有收到+MQTTSUB:响应，继续等待
                        // printf("MQTT AT+MQTTSUB command received OK, waiting for +MQTTSUB: response...\r\n");
                        // 不清空接收缓冲区，继续等待完整响应
                        return 0;
                    }
                    // 已经收到+MQTTSUB:响应，可以处理
                }
                // 检查是否是AT+MQTTPUB命令，需要等待">"提示或"+MQTTPUB:"响应
                else if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTPUB") != NULL) {
                    // 首先检查是否收到"+MQTTPUB:"响应（发布成功标志）
                    if (strstr((const char *)rx_data, "+MQTTPUB:") != NULL) {
                        // 检查发布结果：+MQTTPUB: 1,1 表示成功，+MQTTPUB: 1,0 表示失败
                        bool publish_success = false;
                        if (strstr((const char *)rx_data, "+MQTTPUB: 1,1") != NULL) {
                            publish_success = true;
                        }
                        
                        if (publish_success) {
                            // 发布成功，重置失败计数和发布状态
                            g_mqtt_manager.publish_fail_count = 0;
                            g_mqtt_manager.publish_waiting_response = false;
                            g_mqtt_manager.last_publish_time = 0;
                            g_publish_state = PUBLISH_STATE_IDLE;  // 重置发布状态机
                            // // printf("MQTT AT+MQTTPUB: received +MQTTPUB response, publish successful\r\n");
                            if (g_event_callback) {
                                g_event_callback(MQTT_EVENT_PUBLISH_SUCCESS, NULL);
                            }
                        } else {
                            // 发布失败，增加失败计数
                            g_mqtt_manager.publish_fail_count++;
                            g_mqtt_manager.publish_waiting_response = false;
                            g_mqtt_manager.last_publish_time = 0;
                            g_publish_state = PUBLISH_STATE_IDLE;  // 重置发布状态机
                            // // printf("MQTT AT+MQTTPUB: publish failed, fail count: %d\r\n", g_mqtt_manager.publish_fail_count);
                            if (g_event_callback) {
                                g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
                            }
                            
                            // 检查是否达到3次失败（只在第一次达到时设置重启时间）
                            if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                                // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                                // 设置60秒后重启4G（只在第一次达到3次失败时设置）
                                uint32_t current_tick = tick;
                                if (current_tick + 6000 >= 60000) {
                                    // 处理tick溢出
                                    g_pending_restart_time = (current_tick + 6000) - 60000;
                                } else {
                                    g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                                }
                                g_restart_pending = true;
                            }
                        }
                        
                        // 正常返回OK，发布流程完成
                        g_mqtt_manager.waiting_response = false;
                        g_at_response_result = publish_success ? 1 : -1;
                        uart_driver_flush_rx();
                        return publish_success ? 1 : -1;
                    }
                    // 检查是否收到">"提示（payload发送前的提示）
                    else {
                        bool found_prompt = false;
                        for (uint16_t i = 0; i < len; i++) {
                            if (rx_data[i] == '>') {
                                found_prompt = true;
                                break;
                            }
                        }
                        if (found_prompt) {
                            // 收到">"提示，更新发布状态机
                            // // printf("MQTT AT+MQTTPUB: received '>' prompt\r\n");
                            if (g_publish_state == PUBLISH_STATE_WAIT_PROMPT) {
                                g_publish_state = PUBLISH_STATE_SEND_PAYLOAD;  // 准备发送payload
                            }
                            // 不清空waiting_response，因为payload发送后还需要等待+MQTTPUB:响应
                            return 0;  // 继续等待+MQTTPUB:响应
                        } else {
                            // 还没有收到">"提示或"+MQTTPUB:"响应，继续等待
                            // // printf("MQTT AT+MQTTPUB command received OK, waiting for '>' prompt or +MQTTPUB response...\r\n");
                            // 不清空接收缓冲区，继续等待
                            return 0;
                        }
                    }
                }
                
                // 不是需要特殊处理的命令，正常返回OK
                g_mqtt_manager.waiting_response = false;
                g_at_response_result = 1;
                // 打印完整响应用于调试
                if (response && response_size > 0) {
                    // // printf("MQTT AT response OK: %s\r\n", response);
                }
                uart_driver_flush_rx();
                return 1;
            } else if (found_error) {
                g_mqtt_manager.waiting_response = false;
                g_at_response_result = -1;
                
                // 如果是发布命令失败，增加失败计数
                if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTPUB") != NULL) {
                    g_mqtt_manager.publish_fail_count++;
                    g_mqtt_manager.publish_waiting_response = false;
                    g_mqtt_manager.last_publish_time = 0;
                    
                    // 收到ERROR时，当前这次发布可以视为结束，重置发布状态机，避免后续再超时一次
                    g_publish_state = PUBLISH_STATE_IDLE;
                    g_publish_wait_start = 0;
                    
                    // // printf("MQTT AT+MQTTPUB: ERROR response, fail count: %d\r\n", g_mqtt_manager.publish_fail_count);
                    if (g_event_callback) {
                        g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
                    }
                    
                    // 检查是否达到3次失败（只在第一次达到时设置重启时间，避免不断刷新重启时间）
                    if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                        // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                        // 设置60秒后重启4G（只在第一次达到3次失败时设置）
                        uint32_t current_tick = tick;
                        if (current_tick + 6000 >= 60000) {
                            // 处理tick溢出
                            g_pending_restart_time = (current_tick + 6000) - 60000;
                        } else {
                            g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                        }
                        g_restart_pending = true;
                    }
                }
                
                // 打印完整响应用于调试（ERROR时特别重要）
                // printf("MQTT AT response ERROR, full response: ");
                for (uint16_t i = 0; i < len; i++) {
                    if (rx_data[i] >= 32 && rx_data[i] < 127) {
                        // printf("%c", rx_data[i]);
                    } else if (rx_data[i] == '\r') {
                        // printf("\\r");
                    } else if (rx_data[i] == '\n') {
                        // printf("\\n");
                    } else if (rx_data[i] != 0x00) {
                        // printf("[0x%02X]", rx_data[i]);
                    }
                }
                // printf("\r\n");
                if (response && response_size > 0) {
                    // printf("MQTT AT response ERROR (parsed): %s\r\n", response);
                }
                uart_driver_flush_rx();
                return -1;
            }
            
            // 收到数据但没有OK或ERROR，可能是中间数据
            // 特殊处理：AT+MQTTPUB 的 ">" 提示有时不会带 OK，一定要单独检测
            if (g_current_at_cmd != NULL && strstr(g_current_at_cmd, "AT+MQTTPUB") != NULL) {
                bool found_prompt_only = false;
                for (uint16_t i = 0; i < len; i++) {
                    if (rx_data[i] == '>') {
                        found_prompt_only = true;
                        break;
                    }
                }
                if (found_prompt_only) {
                    // // printf("MQTT AT+MQTTPUB: received '>' prompt without OK\r\n");
                    if (g_publish_state == PUBLISH_STATE_WAIT_PROMPT) {
                        g_publish_state = PUBLISH_STATE_SEND_PAYLOAD;  // 准备发送payload
                    }
                    // 不改变 waiting_response，后续还需要等待 +MQTTPUB: 响应
                }
            }
            
            // 清空缓冲区继续等待后续数据
            uart_driver_flush_rx();
        } else {
            // 接收完成但缓冲区为空，可能是超时或噪声
            uart_driver_flush_rx();
        }
    }
    
    return 0;
}

/**
 * @brief 重启4G模块（重置状态机后重新启动）
 * @return void
 * 
 * 注意：此函数不发送断开命令，因为重启4G后所有状态都会更新。
 * 只需要重置MQTT和4G的状态机状态，然后重新启动4G初始化流程。
 */
static void mqtt_restart_g4_module(void)
{
    // printf("MQTT: Requesting 4G module restart...\r\n");
    
    // 检查重启间隔（至少60秒 = 6000个tick）
    uint32_t current_tick = tick;
    uint32_t elapsed_ticks = 0;
    
    if (g_last_g4_restart_time > 0) {
        if (current_tick >= g_last_g4_restart_time) {
            elapsed_ticks = current_tick - g_last_g4_restart_time;
        } else {
            // tick溢出回绕（tick在60000时回绕）
            elapsed_ticks = (60000 - g_last_g4_restart_time) + current_tick;
        }
        
        if (elapsed_ticks < 6000) {  // 60秒 = 6000个tick（tick单位10ms）
            uint32_t remaining_ticks = 6000 - elapsed_ticks;
            uint32_t remaining_seconds = (remaining_ticks + 99) / 100;  // 向上取整到秒
            // printf("MQTT: 4G restart interval not reached, remaining %d seconds\r\n", remaining_seconds);
            // 设置待重启时间（处理溢出）
            if (g_last_g4_restart_time + 6000 >= 60000) {
                // 会溢出，使用回绕后的值
                g_pending_restart_time = (g_last_g4_restart_time + 6000) - 60000;
            } else {
                g_pending_restart_time = g_last_g4_restart_time + 6000;
            }
            g_restart_pending = true;
            return;
        }
    }
    
    // 记录重启时间
    g_last_g4_restart_time = current_tick;
    g_pending_restart_time = 0;
    g_restart_pending = false;
    
    // 清空串口接收缓冲区，避免旧数据干扰
    uart_driver_flush_rx();
    
    // ========== 先关闭4G模块内部的MQTT连接 ==========
    // 重要：重启4G前先关闭MQTT连接，清除4G模块内部的MQTT状态
    // 这样可以避免4G模块保留旧的MQTT连接状态导致连接失败
    // 注意：这里不等待响应，因为4G可能已经断开或正在重启
    // printf("MQTT: Closing MQTT connection in 4G module before restart...\r\n");
    uart_driver_send_string("AT+MQTTCLOSE=1\r\n");
    // 短暂延迟，确保命令发送完成（但不等待响应）
    // 注意：这里不等待响应，避免阻塞，因为4G可能已经断开
    
    // ========== 重置MQTT状态机 ==========
    // 重置MQTT发布相关状态
    g_mqtt_manager.publish_fail_count = 0;
    g_mqtt_manager.publish_waiting_response = false;
    g_mqtt_manager.last_publish_time = 0;
    g_mqtt_manager.waiting_response = false;
    g_mqtt_manager.is_connected = false;
    g_mqtt_manager.reconnect_count = 0;
    g_mqtt_manager.state = MQTT_STATE_IDLE;
    // 重置发布状态机
    g_publish_state = PUBLISH_STATE_IDLE;
    
    // 重置MQTT错误相关变量（这些是mqtt_manager.c中的静态变量）
    g_error_time = 0;
    g_last_error_state = MQTT_STATE_IDLE;
    g_max_retry_reached = false;
    
    // 重要：强制重置连接流程标志（移到全局作用域后可以直接重置）
    // 这确保了重启4G后，下次连接时会重新设置用户信息和Will消息
    g_user_info_set = false;
    g_will_set = false;
    // printf("MQTT: Reset connection flags (user_info_set=%d, will_set=%d)\r\n", 
    //        g_user_info_set, g_will_set);
    
    // ========== 重置4G状态机 ==========
    // 检查4G当前状态，如果不在IDLE或ERROR状态，强制重置到ERROR状态
    // 这样g4_manager_start()才能正常启动
    g4_state_t g4_state = g4_manager_get_state();
    if (g4_state != G4_STATE_IDLE && g4_state != G4_STATE_ERROR) {
        // printf("MQTT: 4G state is %d, resetting to ERROR state...\r\n", g4_state);
        // 直接修改4G状态到ERROR，这样g4_manager_start()可以正常启动
        // 注意：g_g4_manager在4g_manager.c中是全局变量，可以通过头文件访问
        extern g4_manager_t g_g4_manager;
        g_g4_manager.state = G4_STATE_ERROR;
        g_g4_manager.network_info.is_connected = false;
        g_g4_manager.waiting_response = false;
        memset(g_g4_manager.network_info.ip_address, 0, sizeof(g_g4_manager.network_info.ip_address));
    }
    
    // 重新启动4G模块（g4_manager_start()会重置重试计数和错误标志，并触发电源开启序列）
    // printf("MQTT: Restarting 4G module (resetting state machines and power sequence)...\r\n");
    if (!g4_manager_start()) {
        // printf("MQTT: 4G start failed, current state=%d, will retry in next cycle\r\n", g4_manager_get_state());
        // 如果启动失败，保持ERROR状态，下次循环时重试
    }
}

/**
 * @brief 设置MQTT用户信息
 * @return void
 */
static void mqtt_set_user_info(void)
{   
    // 使用足够大的缓冲区，确保能接收完整响应
     char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTUSER=1,\"%s\",\"%s\",\"%s\"", 
              MQTT_USERNAME, MQTT_PASSWORD,MQTT_CLIENT_ID);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_AT_TIMEOUT * 1000, response, sizeof(response));
  
}

/**
 * @brief 设置MQTT Will消息
 * @return void
 */
static void mqtt_set_will_message(void)
{
#if MQTT_WILL_ENABLE
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTWILL=1,\"%s\",%d,%d,\"%s\"", 
             MQTT_WILL_TOPIC, MQTT_WILL_QOS, MQTT_WILL_RETAIN, MQTT_WILL_MESSAGE);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_AT_TIMEOUT * 1000, response, sizeof(response));
#endif
}

/**
 * @brief 建立MQTT连接
 * @return void
 */
static void mqtt_connect(void)
{   
    // printf("mqtt start connect\r\n");
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTOPEN=1,\"%s\",%d,%d,%d", 
             MQTT_SERVER_URL, MQTT_SERVER_PORT, MQTT_CLEAN_SESSION, MQTT_KEEP_ALIVE);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_CONNECT_TIMEOUT * 1000, response, sizeof(response));
}

/**
 * @brief 订阅主题
 * @param topic 主题名称
 * @param qos QoS等级
 * @return void
 */
static void mqtt_subscribe_topic(const char *topic, uint8_t qos)
{
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTSUB=1,\"%s\",%d", topic, qos);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_AT_TIMEOUT * 1000, response, sizeof(response));
}

/**
 * @brief 更新MQTT主题（根据client_id动态生成）
 * @return void
 */
void mqtt_update_topics(void)
{
    snprintf(g_mqtt_topic_status, sizeof(g_mqtt_topic_status), 
             "device/%s/status", g_mqtt_client_id);
    snprintf(g_mqtt_topic_cmd_down, sizeof(g_mqtt_topic_cmd_down), 
             "device/%s/cmd", g_mqtt_client_id);
    snprintf(g_mqtt_topic_alarm, sizeof(g_mqtt_topic_alarm), 
             "device/%s/alarm", g_mqtt_client_id);
    snprintf(g_mqtt_topic_low_alarm_set, sizeof(g_mqtt_topic_low_alarm_set),
             "device/%s/alarm_low_set", g_mqtt_client_id);
    snprintf(g_mqtt_will_topic, sizeof(g_mqtt_will_topic), 
             "device/%s/will", g_mqtt_client_id);
}

/**
 * @brief 解析接收到的MQTT消息
 * @param response 响应字符串
 * @param message 消息结构体指针
 * @return true: 解析成功, false: 解析失败
 */
static bool mqtt_parse_message(const char *response, mqtt_message_t *message)
{
    if (response == NULL || message == NULL) {
        return false;
    }
    
    // 初始化message结构体
    memset(message, 0, sizeof(mqtt_message_t));
    
    // 解析格式: +MQTTMSG: 1,0,"test1","123"
    const char *pos = strstr(response, "+MQTTMSG:");
    if (pos == NULL) {
        return false;
    }
    
    pos += strlen("+MQTTMSG:");
    
    // 跳过空格和换行符
    while (*pos == ' ' || *pos == '\r' || *pos == '\n' || *pos == '\t') {
        pos++;
    }
    
    // 解析client_id和qos
    int client_id, qos;
    if (sscanf(pos, "%d,%d,", &client_id, &qos) < 2) {
        return false;
    }
    
    message->qos = qos;
    
    // 查找topic的开始引号
    const char *topic_start = strchr(pos, '"');
    if (topic_start == NULL) {
        return false;
    }
    topic_start++;  // 跳过开始引号
    
    // 查找topic的结束引号
    const char *topic_end = strchr(topic_start, '"');
    if (topic_end == NULL) {
        return false;
    }
    
    // 复制topic
    uint16_t topic_len = topic_end - topic_start;
    if (topic_len >= sizeof(message->topic)) {
        topic_len = sizeof(message->topic) - 1;
    }
    memcpy(message->topic, topic_start, topic_len);
    message->topic[topic_len] = '\0';
    
    // 查找payload的开始引号（在topic结束引号之后）
    const char *payload_start = strchr(topic_end + 1, '"');
    if (payload_start == NULL) {
        return false;
    }
    payload_start++;  // 跳过开始引号
    
    // 查找payload的结束引号
    // 注意：payload可能包含未转义的双引号（如JSON格式），所以需要找到最后一个双引号
    // 从字符串末尾向前查找，找到最后一个双引号（在换行符之前）
    const char *payload_end = NULL;
    
    // 先找到换行符或字符串结束的位置，作为搜索的上限
    const char *line_end = strchr(payload_start, '\r');
    if (line_end == NULL) {
        line_end = strchr(payload_start, '\n');
    }
    if (line_end == NULL) {
        line_end = payload_start + strlen(payload_start);
    }
    
    // 从换行符位置向前查找最后一个双引号
    // 注意：需要跳过转义的双引号（\"），但4G模块可能不转义，直接发送原始双引号
    for (const char *p = line_end - 1; p >= payload_start; p--) {
        if (*p == '"') {
            // 检查是否是转义的双引号（前面是反斜杠）
            if (p > payload_start && *(p - 1) == '\\') {
                // 这是转义的双引号，继续向前查找
                continue;
            }
            // 找到未转义的双引号，这就是payload的结束引号
            payload_end = p;
            break;
        }
    }
    
    if (payload_end == NULL) {
        // 如果找不到结束引号，使用换行符位置作为结束（可能是格式错误）
        payload_end = line_end;
    }
    
    // 复制payload
    uint16_t payload_len = payload_end - payload_start;
    if (payload_len >= sizeof(message->payload)) {
        payload_len = sizeof(message->payload) - 1;
        // printf("MQTT parse warning: payload truncated from %d to %d bytes\r\n", 
    //        (int)(payload_end - payload_start), payload_len);
    }
    memcpy(message->payload, payload_start, payload_len);
    message->payload[payload_len] = '\0';
    message->payload_len = payload_len;
    
    return true;
}

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

void mqtt_manager_init(mqtt_event_callback_t callback)
{
    memset(&g_mqtt_manager, 0, sizeof(mqtt_manager_t));
    g_mqtt_manager.state = MQTT_STATE_IDLE;
    g_mqtt_manager.client_id = 1;
    g_mqtt_manager.publish_fail_count = 0;
    g_mqtt_manager.publish_waiting_response = false;
    g_mqtt_manager.last_publish_time = 0;
    g_event_callback = callback;
    
    // 初始化重启相关变量
    g_last_g4_restart_time = 0;
    g_pending_restart_time = 0;
    g_restart_pending = false;
    
    // 重置连接流程标志
    g_user_info_set = false;
    g_will_set = false;
    
    // 初始化发布状态机
    g_publish_state = PUBLISH_STATE_IDLE;
    g_publish_payload_len = 0;
    g_publish_wait_start = 0;
}

void mqtt_manager_process(void)
{
    static uint32_t state_timeout = 0;
    // 使用全局变量而不是静态变量，方便在重启4G时重置
    bool user_info_set = g_user_info_set;
    bool will_set = g_will_set;
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    int at_result;
    
    // ========== 发布状态机处理（非阻塞） ==========
    if (g_publish_state != PUBLISH_STATE_IDLE) {
        uint32_t current_tick = tick;
        uint32_t elapsed_ticks;
        
        // 计算经过的时间
        if (g_publish_wait_start > 0) {
            if (current_tick >= g_publish_wait_start) {
                elapsed_ticks = current_tick - g_publish_wait_start;
            } else {
                // tick溢出回绕
                elapsed_ticks = (60000 - g_publish_wait_start) + current_tick;
            }
        } else {
            elapsed_ticks = 0;
        }
        
        switch (g_publish_state) {
            case PUBLISH_STATE_WAIT_PROMPT:
                // 等待">"提示，超时时间5秒
                if (elapsed_ticks > 500) {  // 5秒 = 500个tick
                    // printf("MQTT: Publish timeout waiting for '>' prompt\r\n");
                    g_mqtt_manager.publish_fail_count++;
                    g_publish_state = PUBLISH_STATE_IDLE;
                    g_mqtt_manager.publish_waiting_response = false;
                    g_mqtt_manager.last_publish_time = 0;
                    g_publish_wait_start = 0;
                    if (g_event_callback) {
                        g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
                    }
                    
                    // 检查是否达到3次失败
                    if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                        // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                        uint32_t current_tick = tick;
                        if (current_tick + 6000 >= 60000) {
                            g_pending_restart_time = (current_tick + 6000) - 60000;
                        } else {
                            g_pending_restart_time = current_tick + 6000;
                        }
                        g_restart_pending = true;
                    }
                }
                break;
                
            case PUBLISH_STATE_SEND_PAYLOAD:
                // 发送payload
                // printf("MQTT publish: sending payload (%d bytes)\r\n", g_publish_payload_len);
                uart_driver_send_data(g_publish_payload, g_publish_payload_len);
                // 进入等待响应状态
                g_publish_state = PUBLISH_STATE_WAIT_RESPONSE;
                g_publish_wait_start = tick;  // 重新计时
                break;
                
            case PUBLISH_STATE_WAIT_RESPONSE:
                // 等待+MQTTPUB响应，超时时间5秒
                if (elapsed_ticks > 500) {  // 5秒 = 500个tick
                    // printf("MQTT: Publish timeout waiting for +MQTTPUB response\r\n");
                    g_mqtt_manager.publish_fail_count++;
                    g_publish_state = PUBLISH_STATE_IDLE;
                    g_mqtt_manager.publish_waiting_response = false;
                    g_mqtt_manager.last_publish_time = 0;
                    g_publish_wait_start = 0;
                    if (g_event_callback) {
                        g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
                    }
                    
                    // 检查是否达到3次失败
                    if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                        // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                        uint32_t current_tick = tick;
                        if (current_tick + 6000 >= 60000) {
                            g_pending_restart_time = (current_tick + 6000) - 60000;
                        } else {
                            g_pending_restart_time = current_tick + 6000;
                        }
                        g_restart_pending = true;
                    }
                }
                break;
                
            default:
                break;
        }
    }
    
    // 检查发布超时（如果发布后超过5秒未收到响应，视为失败）- 兼容旧逻辑
    if (g_mqtt_manager.publish_waiting_response && g_mqtt_manager.last_publish_time > 0 && 
        g_publish_state == PUBLISH_STATE_IDLE) {
        uint32_t current_tick = tick;
        uint32_t elapsed_ticks;
        
        if (current_tick >= g_mqtt_manager.last_publish_time) {
            elapsed_ticks = current_tick - g_mqtt_manager.last_publish_time;
        } else {
            // tick溢出回绕
            elapsed_ticks = (60000 - g_mqtt_manager.last_publish_time) + current_tick;
        }
        
        // 5秒超时 = 500个tick
        if (elapsed_ticks > 500) {
            g_mqtt_manager.publish_fail_count++;
            g_mqtt_manager.publish_waiting_response = false;
            g_mqtt_manager.last_publish_time = 0;
            // printf("MQTT: Publish timeout (no response), fail count: %d\r\n", g_mqtt_manager.publish_fail_count);
            if (g_event_callback) {
                g_event_callback(MQTT_EVENT_PUBLISH_FAILED, NULL);
            }
            
            // 检查是否达到3次失败（只在第一次达到时设置重启时间）
            if (g_mqtt_manager.publish_fail_count >= 3 && !g_restart_pending) {
                // printf("MQTT: Publish failed %d times, will restart 4G after 60s\r\n", g_mqtt_manager.publish_fail_count);
                // 设置60秒后重启4G（只在第一次达到3次失败时设置）
                uint32_t current_tick = tick;
                if (current_tick + 6000 >= 60000) {
                    // 处理tick溢出
                    g_pending_restart_time = (current_tick + 6000) - 60000;
                } else {
                    g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                }
                g_restart_pending = true;
            }
        }
    }
    
    // 检查4G是否达到最大重试次数，如果是则设置60秒后重启
    // 通过检查4G状态和重试计数来判断
    static uint32_t g4_error_start_time = 0;
    static bool g4_max_retry_handled = false;
    
    if (g4_manager_get_state() == G4_STATE_ERROR) {
        // 4G在ERROR状态，检查是否达到最大重试次数
        if (g4_error_start_time == 0) {
            g4_error_start_time = tick;
            g4_max_retry_handled = false;
        } else {
            // 检查4G是否在ERROR状态超过一定时间（说明可能已达到最大重试次数）
            uint32_t elapsed = (tick >= g4_error_start_time) ? 
                               (tick - g4_error_start_time) : 
                               (60000 - g4_error_start_time + tick);
            
            // 如果4G在ERROR状态超过5秒且未处理，设置60秒后重启
            // 注意：这里假设如果4G达到最大重试次数，会保持在ERROR状态
            if (elapsed > 500 && !g4_max_retry_handled && !g_restart_pending) {  // 5秒 = 500个tick
                // printf("MQTT: 4G in ERROR state for %d ticks, will restart 4G after 60s\r\n", elapsed);
                uint32_t current_tick = tick;
                if (current_tick + 6000 >= 60000) {
                    // 处理tick溢出
                    g_pending_restart_time = (current_tick + 6000) - 60000;
                } else {
                    g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                }
                g_restart_pending = true;
                g4_max_retry_handled = true;
            }
        }
    } else {
        // 4G不在ERROR状态，重置检查标志
        g4_error_start_time = 0;
        g4_max_retry_handled = false;
    }
    
    // 检查待重启时间
    if (g_restart_pending && g_pending_restart_time > 0) {
        uint32_t current_tick = tick;
        bool should_restart = false;
        
        // 处理tick溢出情况
        if (current_tick >= g_pending_restart_time) {
            // 正常情况：当前时间已经超过目标时间
            uint32_t elapsed = current_tick - g_pending_restart_time;
            // 如果已经超过目标时间，执行重启
            if (elapsed < 60000) {
                should_restart = true;
            }
        } else {
            // 当前时间小于目标时间，可能是tick溢出
            // 检查是否已经超过目标时间（通过计算差值）
            uint32_t diff = g_pending_restart_time - current_tick;
            // tick在60000回绕。差值异常大说明已经发生回绕。
            if (diff > 30000) {
                should_restart = true;
            }
        }
        
        // 如果应该重启，执行重启
        if (should_restart) {
            // printf("MQTT: Restart time reached (current_tick=%d, pending_time=%d, fail_count=%d), executing 4G restart...\r\n", 
            //        current_tick, g_pending_restart_time, g_mqtt_manager.publish_fail_count);
            mqtt_restart_g4_module();
        }
    }
    
    // 检查4G网络是否连接
    if (!g4_manager_is_connected() && g_mqtt_manager.state != MQTT_STATE_IDLE) {
        // 4G网络断开，MQTT也应该断开
        if (g_mqtt_manager.state == MQTT_STATE_READY) {
            g_mqtt_manager.is_connected = false;
            g_last_error_state = g_mqtt_manager.state;
            g_mqtt_manager.state = MQTT_STATE_ERROR;
            if (g_event_callback) {
                g_event_callback(MQTT_EVENT_DISCONNECTED, NULL);
            }
        }
        return;
    }
    
    // 检查AT指令响应
    if (g_mqtt_manager.waiting_response) {
        at_result = mqtt_check_at_response(response, sizeof(response));
    } else {
        at_result = g_at_response_result;
        g_at_response_result = 0;
    }
    
    // 状态机处理
    switch (g_mqtt_manager.state) {
        case MQTT_STATE_IDLE:
            // 空闲状态，等待连接请求
            // 重置连接流程标志（重要：确保每次连接都重新设置用户信息和Will消息）
            g_user_info_set = false;
            g_will_set = false;
            user_info_set = false;
            will_set = false;
            state_timeout = 0;
            // 重置所有主题的订阅标志
            for (uint8_t i = 0; i < MQTT_SUBSCRIBE_LIST_SIZE; i++) {
                g_subscribe_list[i].subscribed = false;
            }
            // 重置AT响应相关变量，避免旧响应干扰
            g_at_response_result = 0;
            g_mqtt_manager.waiting_response = false;
            break;
            
        case MQTT_STATE_CONNECTING:
            // 先检查响应结果
            if (at_result == 1) {
                // 检查是否是用户信息设置响应
                if (!user_info_set && strstr(response, "+MQTTUSER") != NULL) {
                    // 用户信息设置完成
                    g_user_info_set = true;
                    user_info_set = true;
                    // 清除响应结果，确保下一状态使用新的响应
                    g_at_response_result = 0;
                    memset(response, 0, sizeof(response));
                    // 设置Will消息
                    mqtt_set_will_message();
                } 
                // 检查是否是Will消息设置响应
                else if (!will_set && strstr(response, "+MQTTWILL") != NULL) {
                    // Will消息设置完成，开始连接
                    g_will_set = true;
                    will_set = true;
                    // 清除响应结果，确保下一状态使用新的响应
                    g_at_response_result = 0;
                    memset(response, 0, sizeof(response));
                    state_timeout = tick;
                    mqtt_connect();
                } 
                // 检查是否是MQTT连接响应
                else if (strstr(response, "+MQTTOPEN:") != NULL) {
                    // 检查连接结果：+MQTTOPEN: 1,1 表示成功
                    if (strstr(response, "+MQTTOPEN: 1,1") != NULL) {
                        // MQTT连接成功
                        // printf("MQTT connected successfully\r\n");
                        // 连接成功，重置重试计数和最大重试标志
                        g_mqtt_manager.reconnect_count = 0;
                        g_max_retry_reached = false;
                        g_mqtt_manager.is_connected = true;
                        // 清除响应结果
                        g_at_response_result = 0;
                        memset(response, 0, sizeof(response));
                        // 进入订阅状态，订阅索引会在状态机中自动从0开始
                        g_mqtt_manager.state = MQTT_STATE_SUBSCRIBING;
                        state_timeout = tick;
                        if (g_event_callback) {
                            g_event_callback(MQTT_EVENT_CONNECTED, NULL);
                        }
                    } else {
                        // 连接失败（状态码不是1,1，可能是1,2或其他值）
                        // printf("MQTT connect failed: %s\r\n", response);
                        // 打印详细错误信息
                        const char *mqtopen_pos = strstr(response, "+MQTTOPEN:");
                        if (mqtopen_pos != NULL) {
                            // 提取错误码（格式：+MQTTOPEN: 1,2）
                            // printf("MQTT connect error response: %s\r\n", mqtopen_pos);
                            // 状态码说明：1,1=成功，1,2=失败，1,3=已连接等
                            if (strstr(mqtopen_pos, "1,2") != NULL) {
                                // printf("MQTT connect error: Connection failed (code 1,2)\r\n");
                            } else if (strstr(mqtopen_pos, "1,3") != NULL) {
                                // printf("MQTT connect error: Already connected (code 1,3)\r\n");
                            } else {
                                // printf("MQTT connect error: Unknown error code\r\n");
                            }
                        }
                        g_last_error_state = g_mqtt_manager.state;
                        g_mqtt_manager.state = MQTT_STATE_ERROR;
                        if (g_event_callback) {
                            g_event_callback(MQTT_EVENT_ERROR, NULL);
                        }
                    }
                }
            } else if (at_result == -1) {
                // AT指令响应错误
                // printf("MQTT AT command ERROR, response: %s\r\n", response);
                // 检查是否是用户信息设置失败
                if (!user_info_set) {
                    // printf("MQTT user info setup failed, check username/password/server config\r\n");
                } else if (!will_set) {
                    // printf("MQTT will message setup failed\r\n");
                } else {
                    // printf("MQTT connect failed\r\n");
                }
                g_last_error_state = g_mqtt_manager.state;
                g_mqtt_manager.state = MQTT_STATE_ERROR;
                if (g_event_callback) {
                    g_event_callback(MQTT_EVENT_ERROR, NULL);
                }
            } else if (!g_mqtt_manager.waiting_response) {
                // 没有在等待响应，检查是否需要发送设置指令
                // 重要：必须按顺序执行：用户信息 -> Will消息 -> 连接
                if (!user_info_set) {
                    // 需要设置用户信息
                    // printf("MQTT: Setting user info (step 1/3)...\r\n");
                    mqtt_set_user_info();
                    state_timeout = tick;
                } else if (!will_set) {
                    // 用户信息已设置，需要设置Will消息
                    // printf("MQTT: Setting will message (step 2/3)...\r\n");
                    mqtt_set_will_message();
                    state_timeout = tick;
                } else {
                    // 用户信息和Will消息都已设置，开始连接
                    // printf("MQTT: User info and will message set, starting connection (step 3/3)...\r\n");
                    state_timeout = tick;
                    mqtt_connect();
                }
            } else {
                // 正在等待响应，检查超时（30秒 = 3000个tick）
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (60000 - state_timeout + tick);
                if (elapsed_ticks > 3000) {  // 30秒超时
                    // printf("MQTT connect timeout\r\n");
                    g_mqtt_manager.waiting_response = false;
                    g_last_error_state = g_mqtt_manager.state;
                    g_mqtt_manager.state = MQTT_STATE_ERROR;
                    if (g_event_callback) {
                        g_event_callback(MQTT_EVENT_ERROR, NULL);
                    }
                }
            }
            break;
            
        case MQTT_STATE_SUBSCRIBING:
            {
                // 静态变量：当前订阅的主题索引
                static uint8_t subscribe_index = 0;
                static mqtt_state_t last_state = MQTT_STATE_IDLE;
                
                // 检测状态变化，如果刚刚进入订阅状态，重置索引和订阅标志
                if (last_state != MQTT_STATE_SUBSCRIBING) {
                    subscribe_index = 0;
                    // 重置所有主题的订阅标志
                    for (uint8_t i = 0; i < MQTT_SUBSCRIBE_LIST_SIZE; i++) {
                        g_subscribe_list[i].subscribed = false;
                    }
                    // printf("MQTT entering subscribe state, will subscribe %d topics\r\n", MQTT_SUBSCRIBE_LIST_SIZE);
                }
                last_state = MQTT_STATE_SUBSCRIBING;
                
                // 先检查响应结果
                if (at_result == 1) {
                    // 检查订阅响应：+MQTTSUB: 1,1 表示成功
                    if (strstr(response, "+MQTTSUB:") != NULL) {
                        if (strstr(response, "+MQTTSUB: 1,1") != NULL) {
                            // 当前主题订阅成功
                            // printf("MQTT subscribe success [%d/%d]: %s\r\n", 
 //                                  subscribe_index + 1, MQTT_SUBSCRIBE_LIST_SIZE,
 //                                  g_subscribe_list[subscribe_index].topic);
                            
                            // 标记当前主题已订阅
                            g_subscribe_list[subscribe_index].subscribed = true;
                            
                            // 清除响应结果，准备下一个订阅
                            g_at_response_result = 0;
                            memset(response, 0, sizeof(response));
                            
                            // 移动到下一个未订阅的主题
                            subscribe_index++;
                            // 跳过已订阅的主题
                            while (subscribe_index < MQTT_SUBSCRIBE_LIST_SIZE && 
                                   g_subscribe_list[subscribe_index].subscribed) {
                                subscribe_index++;
                            }
                            
                            // 检查是否所有主题都已订阅完成
                            if (subscribe_index >= MQTT_SUBSCRIBE_LIST_SIZE) {
                                // 所有主题订阅完成
                                // printf("MQTT all topics subscribed successfully\r\n");
                                // 订阅成功，重置重试计数和最大重试标志
                                g_mqtt_manager.reconnect_count = 0;
                                g_max_retry_reached = false;
                                subscribe_index = 0;  // 重置索引
                                g_mqtt_manager.state = MQTT_STATE_READY;
                                state_timeout = 0;
                            } else {
                                // 还有主题需要订阅，继续订阅下一个
                                // 不设置waiting_response，让状态机继续发送下一个订阅命令
                            }
                        } else {
                            // 订阅失败
                            // printf("MQTT subscribe failed [%d/%d]: %s, response: %s\r\n", 
 //                                  subscribe_index + 1, MQTT_SUBSCRIBE_LIST_SIZE,
 //                                  g_subscribe_list[subscribe_index].topic, response);
                            subscribe_index = 0;  // 重置索引
                            g_last_error_state = g_mqtt_manager.state;
                            g_mqtt_manager.state = MQTT_STATE_ERROR;
                        }
                    }
                } else if (at_result == -1) {
                    // 订阅失败
                    // printf("MQTT subscribe ERROR [%d/%d]: %s\r\n", 
//                           subscribe_index + 1, MQTT_SUBSCRIBE_LIST_SIZE,
//                           g_subscribe_list[subscribe_index].topic);
                    subscribe_index = 0;  // 重置索引
                    g_last_error_state = g_mqtt_manager.state;
                    g_mqtt_manager.state = MQTT_STATE_ERROR;
                } else if (!g_mqtt_manager.waiting_response) {
                    // 没有在等待响应，发送订阅指令
                    // 跳过已订阅的主题
                    while (subscribe_index < MQTT_SUBSCRIBE_LIST_SIZE && 
                           g_subscribe_list[subscribe_index].subscribed) {
                        subscribe_index++;
                    }
                    
                    if (subscribe_index < MQTT_SUBSCRIBE_LIST_SIZE) {
                        // printf("MQTT subscribing [%d/%d]: %s (QoS=%d)\r\n", 
//                               subscribe_index + 1, MQTT_SUBSCRIBE_LIST_SIZE,
//                               g_subscribe_list[subscribe_index].topic,
//                               g_subscribe_list[subscribe_index].qos);
                        mqtt_subscribe_topic(g_subscribe_list[subscribe_index].topic,
                                            g_subscribe_list[subscribe_index].qos);
                        state_timeout = tick;
                    } else {
                        // 所有主题已订阅完成
                        // printf("MQTT all topics subscribed successfully\r\n");
                        subscribe_index = 0;
                        g_mqtt_manager.state = MQTT_STATE_READY;
                    }
                } else {
                    // 正在等待响应，检查超时（10秒 = 1000个tick）
                    uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (60000 - state_timeout + tick);
                    if (elapsed_ticks > 1000) {  // 10秒超时
                        // printf("MQTT subscribe timeout [%d/%d]: %s\r\n", 
//                               subscribe_index + 1, MQTT_SUBSCRIBE_LIST_SIZE,
//                               g_subscribe_list[subscribe_index].topic);
                        g_mqtt_manager.waiting_response = false;
                        subscribe_index = 0;  // 重置索引
                        g_last_error_state = g_mqtt_manager.state;
                        g_mqtt_manager.state = MQTT_STATE_ERROR;
                    }
                }
            }
            break;
            
        case MQTT_STATE_READY:
            // 检查是否有消息接收
            if (uart_driver_is_receive_complete()) {
                uint8_t rx_data[256];
                uint16_t len = uart_driver_receive_data(rx_data, sizeof(rx_data));
                
                if (len > 0) {
                    // 确保字符串以\0结尾
                    if (len >= sizeof(rx_data)) {
                        len = sizeof(rx_data) - 1;
                    }
                    rx_data[len] = '\0';
                    
                    // 检查是否是MQTT消息
                    if (strstr((char *)rx_data, "+MQTTMSG:") != NULL) {
                        // 初始化message结构体
                        mqtt_message_t message;
                        memset(&message, 0, sizeof(mqtt_message_t));
                        
                        if (mqtt_parse_message((char *)rx_data, &message)) {
                            mqtt_manager_handle_message(&message);
                        }
                    }
                    
                    uart_driver_flush_rx();
                }
            }
            break;
            
        case MQTT_STATE_DISCONNECTING:
            // 先检查响应结果
            if (at_result == 1) {
                // 检查断开响应：+MQTTCLOSE: 1,1 表示成功
                if (strstr(response, "+MQTTCLOSE:") != NULL) {
                    if (strstr(response, "+MQTTCLOSE: 1,1") != NULL) {
                        // 断开成功
                        // printf("MQTT disconnected successfully\r\n");
                        g_mqtt_manager.is_connected = false;
                        g_mqtt_manager.state = MQTT_STATE_IDLE;
                        // 清除响应结果
                        g_at_response_result = 0;
                        memset(response, 0, sizeof(response));
                        if (g_event_callback) {
                            g_event_callback(MQTT_EVENT_DISCONNECTED, NULL);
                        }
                    } else {
                        // 断开失败
                        // printf("MQTT disconnect failed: %s\r\n", response);
                        g_last_error_state = g_mqtt_manager.state;
                        g_mqtt_manager.state = MQTT_STATE_ERROR;
                    }
                }
            } else if (at_result == -1) {
                // 断开失败
                // printf("MQTT disconnect ERROR\r\n");
                g_last_error_state = g_mqtt_manager.state;
                g_mqtt_manager.state = MQTT_STATE_ERROR;
            } else {
                // 正在等待响应，检查超时
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (60000 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("MQTT disconnect timeout\r\n");
                    g_mqtt_manager.waiting_response = false;
                    g_mqtt_manager.is_connected = false;
                    g_mqtt_manager.state = MQTT_STATE_IDLE;
                }
            }
            break;
            
        case MQTT_STATE_RECONNECTING:
            // 重连逻辑
            g_mqtt_manager.reconnect_count++;
            if (g_mqtt_manager.reconnect_count > MQTT_MAX_RECONNECT) {
                g_last_error_state = g_mqtt_manager.state;
                g_mqtt_manager.state = MQTT_STATE_ERROR;
            } else {
                g_mqtt_manager.state = MQTT_STATE_CONNECTING;
                mqtt_set_user_info();
            }
            break;
            
        case MQTT_STATE_ERROR:
            {
                // 错误状态，实现错误恢复逻辑
                static uint32_t error_retry_delay = 0;
                static bool error_retry_init = false;
                
                // 如果已达到最大重试次数，停止重试
                if (g_max_retry_reached) {
                    // 保持在ERROR状态，等待外部调用mqtt_manager_connect()重新启动
                    // 不执行任何操作，避免无限循环
                    break;
                }
                
                // 初始化错误重试
                if (!error_retry_init) {
                    g_error_time = tick;
                    error_retry_delay = 0;
                    error_retry_init = true;
                    g_mqtt_manager.reconnect_count++;
                    // printf("MQTT Error occurred, retry count: %d\r\n", g_mqtt_manager.reconnect_count);
                    
                    // 检查是否达到最大重试次数（最多重试3次）
                    if (g_mqtt_manager.reconnect_count > 3) {
                        // printf("MQTT Error: Max retry count reached (%d), will restart 4G after 60s\r\n", g_mqtt_manager.reconnect_count);
                        g_max_retry_reached = true;
                        error_retry_init = false;
                        if (g_event_callback) {
                            g_event_callback(MQTT_EVENT_ERROR, NULL);
                        }
                        // 设置60秒后重启4G（只在未设置时设置）
                        if (!g_restart_pending) {
                            uint32_t current_tick = tick;
                            if (current_tick + 6000 >= 60000) {
                                // 处理tick溢出
                                g_pending_restart_time = (current_tick + 6000) - 60000;
                            } else {
                                g_pending_restart_time = current_tick + 6000;  // 60秒 = 6000个tick
                            }
                            g_restart_pending = true;
                        }
                        // 保持在ERROR状态，等待重启
                        break;
                    }
                    
                    // 根据错误类型决定恢复策略
                    if (g_last_error_state == MQTT_STATE_CONNECTING) {
                        // 连接阶段错误，延迟3秒后重试
                        error_retry_delay = 300;  // 3秒 = 300个tick
                        // printf("MQTT Connect error, will retry after 3s\r\n");
                    } else if (g_last_error_state == MQTT_STATE_SUBSCRIBING) {
                        // 订阅阶段错误，延迟3秒后重试
                        error_retry_delay = 300;  // 3秒 = 300个tick
                        // printf("MQTT Subscribe error, will retry after 3s\r\n");
                    } else if (g_last_error_state == MQTT_STATE_READY) {
                        // 就绪状态错误（可能是4G断开），延迟5秒后重试
                        error_retry_delay = 500;  // 5秒 = 500个tick
                        // printf("MQTT Ready state error, will retry after 5s\r\n");
                    } else {
                        // 未知错误，延迟3秒后重试
                        error_retry_delay = 300;  // 3秒 = 300个tick
                        // printf("MQTT Unknown error, will retry after 3s\r\n");
                    }
                }
                
                // 检查延迟时间是否到达
                uint32_t elapsed_ticks = (tick >= g_error_time) ? (tick - g_error_time) : (60000 - g_error_time + tick);
                if (elapsed_ticks >= error_retry_delay) {
                    // printf("MQTT Error: Retrying connection... (retry %d/3)\r\n", g_mqtt_manager.reconnect_count);
                    // 重置错误重试标志
                    error_retry_init = false;
                    g_error_time = 0;
                    
                    // 根据错误前的状态决定恢复策略，从失败的状态重试
                    if (g_last_error_state == MQTT_STATE_CONNECTING) {
                        // 连接阶段错误，从连接状态重试
                        // 重置连接状态标志
                        g_user_info_set = false;
                        g_will_set = false;
                        user_info_set = false;
                        will_set = false;
                        g_mqtt_manager.state = MQTT_STATE_CONNECTING;
                        g_mqtt_manager.waiting_response = false;
                        // 重新设置用户信息
                        mqtt_set_user_info();
                    } else if (g_last_error_state == MQTT_STATE_SUBSCRIBING) {
                        // 订阅阶段错误，从订阅状态重试
                        // 连接已成功，只需要重新订阅（索引会在状态机中自动从0开始）
                        g_mqtt_manager.state = MQTT_STATE_SUBSCRIBING;
                        g_mqtt_manager.waiting_response = false;
                        // 状态机会自动从索引0开始重新订阅所有主题
                    } else if (g_last_error_state == MQTT_STATE_READY) {
                        // 就绪状态错误（可能是4G断开），需要重新连接
                        // 先检查4G是否连接
                        if (g4_manager_is_connected()) {
                            // 4G已连接，重新开始MQTT连接流程
                            g_user_info_set = false;
                            g_will_set = false;
                            user_info_set = false;
                            will_set = false;
                            g_mqtt_manager.state = MQTT_STATE_CONNECTING;
                            g_mqtt_manager.waiting_response = false;
                            mqtt_set_user_info();
                        } else {
                            // 4G未连接，等待4G连接
                            // printf("MQTT Error: 4G not connected, waiting...\r\n");
                            g_mqtt_manager.state = MQTT_STATE_IDLE;
                        }
                    } else {
                        // 未知错误，回到连接状态
                        g_user_info_set = false;
                        g_will_set = false;
                        user_info_set = false;
                        will_set = false;
                        g_mqtt_manager.state = MQTT_STATE_CONNECTING;
                        g_mqtt_manager.waiting_response = false;
                        mqtt_set_user_info();
                    }
                }
            }
            break;
            
        default:
            break;
    }
}

bool mqtt_manager_connect(void)
{   
    // printf("mqtt_manager_connect\r\n");
    // 检查4G网络是否已连接
    if (!g4_manager_is_connected()) {
        // printf("MQTT connect failed: 4G not connected\r\n");
        return false;
    }
    
    if (g_mqtt_manager.state != MQTT_STATE_IDLE && 
        g_mqtt_manager.state != MQTT_STATE_ERROR) {
        // printf("MQTT connect failed: state is not IDLE or ERROR\r\n");
        return false;
    }
    
    // 重要：先设置状态为CONNECTING，这样状态机会在IDLE状态时重置user_info_set和will_set标志
    // 然后状态机会自动检查这些标志，如果为false则设置用户信息
    g_mqtt_manager.state = MQTT_STATE_CONNECTING;
    g_mqtt_manager.reconnect_count = 0;
    // 重置错误相关变量
    g_error_time = 0;
    g_last_error_state = MQTT_STATE_IDLE;
    g_max_retry_reached = false;
    
    // 重置AT响应相关变量
    g_at_response_result = 0;
    g_mqtt_manager.waiting_response = false;
    
    // 注意：不在这里直接调用mqtt_set_user_info()，而是让状态机处理
    // 状态机会在CONNECTING状态时检查user_info_set标志，如果为false则设置用户信息
    // 这样可以确保状态机逻辑的一致性，并且user_info_set和will_set会在IDLE状态时被重置
    
    return true;
}

void mqtt_manager_disconnect(void)
{
    if (g_mqtt_manager.state != MQTT_STATE_READY) {
        return;
    }
    
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), "AT+MQTTCLOSE=1");
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_AT_TIMEOUT * 1000, response, sizeof(response));
    
    g_mqtt_manager.state = MQTT_STATE_DISCONNECTING;
}

bool mqtt_manager_publish(const char *topic, uint8_t qos, uint8_t retain, 
                          const uint8_t *payload, uint16_t payload_len)
{
    // 检查MQTT连接状态
    if (!g_mqtt_manager.is_connected || g_mqtt_manager.state != MQTT_STATE_READY) {
        return false;
    }
    
    // 检查参数有效性
    if (topic == NULL || payload == NULL || payload_len == 0) {
        return false;
    }
    
    // 检查是否正在发布中（防止重复发布）
    if (g_publish_state != PUBLISH_STATE_IDLE) {
        // printf("MQTT publish: previous publish in progress, skip\r\n");
        return false;
    }
    
    // 检查payload长度
    if (payload_len > sizeof(g_publish_payload)) {
        // printf("MQTT publish: payload too large (%d > %d)\r\n", payload_len, sizeof(g_publish_payload));
        return false;
    }
    
    // 保存发布参数到全局变量（用于状态机处理）
    strncpy(g_publish_topic, topic, sizeof(g_publish_topic) - 1);
    g_publish_topic[sizeof(g_publish_topic) - 1] = '\0';
    g_publish_qos = qos;
    g_publish_retain = retain;
    memcpy(g_publish_payload, payload, payload_len);
    g_publish_payload_len = payload_len;
    
    // 记录发布开始时间
    g_mqtt_manager.last_publish_time = tick;
    g_mqtt_manager.publish_waiting_response = true;
    g_publish_wait_start = tick;
    
    // 使用ODM模式发送（支持长数据）
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTPUB=1,\"%s\",%d,%d,%d", topic, qos, retain, payload_len);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_PUBLISH_TIMEOUT * 1000, response, sizeof(response));
    
    // 进入等待">"提示状态（非阻塞）
    g_publish_state = PUBLISH_STATE_WAIT_PROMPT;
    
    // printf("MQTT publish: command sent, waiting for '>' prompt (non-blocking)\r\n");
    
    return true;
}

bool mqtt_manager_subscribe(const char *topic, uint8_t qos)
{
    // 检查MQTT是否已连接
    if (!g_mqtt_manager.is_connected) {
        // printf("MQTT subscribe failed: not connected\r\n");
        return false;
    }
    
    // 检查当前状态：如果正在订阅中，不允许手动订阅（防止冲突）
    if (g_mqtt_manager.state == MQTT_STATE_SUBSCRIBING) {
        // printf("MQTT subscribe failed: already in subscribing state, please wait\r\n");
        return false;
    }
    
    // 检查主题是否已经在订阅列表中且已订阅
    for (uint8_t i = 0; i < MQTT_SUBSCRIBE_LIST_SIZE; i++) {
        if (strcmp(g_subscribe_list[i].topic, topic) == 0) {
            if (g_subscribe_list[i].subscribed) {
                // printf("MQTT subscribe skipped: topic %s already subscribed\r\n", topic);
                return true;  // 已订阅，返回成功
            } else {
                // 在列表中但未订阅，更新QoS并订阅
                g_subscribe_list[i].qos = qos;
                mqtt_subscribe_topic(topic, qos);
                return true;
            }
        }
    }
    
    // 主题不在列表中，直接订阅（动态订阅）
    printf("MQTT subscribing dynamic topic: %s (QoS=%d)\r\n", topic, qos);
    mqtt_subscribe_topic(topic, qos);
    return true;
}

bool mqtt_manager_unsubscribe(const char *topic)
{
    if (!g_mqtt_manager.is_connected) {
        return false;
    }
    
    char response[MQTT_RESPONSE_BUFFER_SIZE];
    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
             "AT+MQTTUNSUB=1,\"%s\"", topic);
    mqtt_send_at_cmd_async(g_at_cmd_buffer, MQTT_AT_TIMEOUT * 1000, response, sizeof(response));
    
    return true;
}

bool mqtt_manager_is_connected(void)
{
    return g_mqtt_manager.is_connected && 
           g_mqtt_manager.state == MQTT_STATE_READY &&
           g4_manager_is_connected();
}

mqtt_state_t mqtt_manager_get_state(void)
{
    return g_mqtt_manager.state;
}

/**
 * @brief 获取TX充电状态
 * @details 从rf_protocol.c获取TX充电状态（check_tx_status的第2位）
 * @retval bool: true=正在充电，false=未充电
 */
extern uint8_t check_tx_status;
#define STATUS_CHARGING (1 << 2)  // TX充电状态位（第2位）
static bool mqtt_get_tx_charging_status(void)
{
    return check_tx_status;
}

/**
 * @brief TX电量平滑处理（防止上传时闪烁，智能趋势限制算法，支持充电状态）
 * @param current_tx_battery 当前TX电量值
 * @return 平滑后的TX电量值
 * 
 * 算法说明：
 * - 充电时：电量固定不变，保持充电开始时的电量值
 * - 放电时：
 *   - 只允许逐渐下降，不允许突然上升（防止测量波动）
 *   - 限制每次下降的最大幅度，防止突然大幅下降
 *   - 忽略小范围上升（防止闪烁）
 */
static uint8_t mqtt_smooth_tx_battery(uint8_t current_tx_battery)
{
    // 检查输入值是否有效（1-100范围）
    // 如果电量值为0或无效，且已经收到过有效值，保持上次值不变
    if ((current_tx_battery == 0 || current_tx_battery > 100) && g_tx_battery_valid) {
        // 电量值无效，可能是未收到新数据，不更新平滑值
        return g_last_smooth_tx_battery;
    }
    
    // 首次收到有效值（1-100），直接使用，不进行平滑处理
    if (!g_tx_battery_valid && current_tx_battery > 0 && current_tx_battery <= 100) {
        g_last_smooth_tx_battery = current_tx_battery;
        g_tx_battery_valid = true;
        g_tx_battery_trend = 0;  // 重置趋势
        return g_last_smooth_tx_battery;
    }
    
    // 获取TX充电状态
    bool is_charging = mqtt_get_tx_charging_status();
    
    // 充电状态变化检测
    static bool last_charging_state = false;
    static uint8_t charging_start_level = 0;  // 充电开始时的电量值（初始为0，表示未收到有效值）
    
    // 检测充电状态变化
    if (is_charging && !last_charging_state) {
        // 刚进入充电状态：记录当前电量，固定显示
        // 只有在已收到有效值时才记录充电开始时的电量
        if (g_tx_battery_valid) {
            charging_start_level = g_last_smooth_tx_battery;
            g_tx_battery_trend = 0;  // 重置趋势
        }
 //       printf("TX充电开始，固定电量: %d%%\n", charging_start_level);
    } else if (!is_charging && last_charging_state) {
        // 刚退出充电状态：允许电量更新
        g_tx_battery_trend = -1;  // 设置为下降趋势
 //       printf("TX充电结束，恢复电量更新\n");
    }
    last_charging_state = is_charging;
    
    // 充电时：电量固定不变（只有在已收到有效值时才固定显示）
    if (is_charging && g_tx_battery_valid) {
        return charging_start_level;
    }
    
    // 放电时：智能平滑处理
    int8_t diff = (int8_t)current_tx_battery - (int8_t)g_last_smooth_tx_battery;
    int8_t abs_diff = (diff < 0) ? -diff : diff;  // 计算绝对值
    
    // 如果电量大幅上升（超过20%），可能是设备重启或重新连接，允许直接更新
    if (diff > 20) {
        // 电量大幅上升，可能是设备状态重置，直接更新
        g_last_smooth_tx_battery = current_tx_battery;
        g_tx_battery_trend = 1;  // 更新为上升趋势
//        printf("TX电量大幅上升（%d%% -> %d%%），可能是设备重启，直接更新\n", 
 //              g_last_smooth_tx_battery - diff, current_tx_battery);
        return g_last_smooth_tx_battery;
    }
    
    // 放电时：小幅度上升不允许（防止测量波动导致的异常上升）
    if (diff > 0) {
        // 出现小幅度上升，保持上次值不变
        return g_last_smooth_tx_battery;
    }
    
    // 处理下降情况
    if (abs_diff < TX_BATTERY_SMOOTH_THRESHOLD) {
        // 小范围下降：允许更新
        if (diff < 0) {
            g_last_smooth_tx_battery = current_tx_battery;
            g_tx_battery_trend = -1;  // 更新为下降趋势
        }
    } else {
        // 大范围变化：限制下降幅度，防止突然大幅下降
        if (diff < 0) {
            int8_t max_drop = -TX_BATTERY_MAX_DROP_PER_UPDATE;
            if (diff < max_drop) {
                // 下降幅度过大，限制为最大允许下降值
                g_last_smooth_tx_battery = g_last_smooth_tx_battery + max_drop;
  //              printf("TX电量下降幅度过大，限制为: %d%% -> %d%%\n", 
   //                  g_last_smooth_tx_battery - max_drop, g_last_smooth_tx_battery);
            } else {
                // 下降幅度在允许范围内，正常更新
                g_last_smooth_tx_battery = current_tx_battery;
            }
            g_tx_battery_trend = -1;  // 更新为下降趋势
        }
    }
    
    return g_last_smooth_tx_battery;
}

/**
 * @brief 发布设备状态（定时上报：温度、电量、充电状态等）
 * @param temperature 温度值
 * @param rx_battery RX电量（0-100）
 * @param tx_battery TX电量（0-100）
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_device_info(float temperature, uint8_t rx_battery, uint8_t tx_battery)
{
    // 对TX电量进行平滑处理（防止上传时闪烁）
    uint8_t smooth_tx_battery = mqtt_smooth_tx_battery(tx_battery);
    
    // 获取充电状态
    extern bool g_is_charging;  // RX充电状态
    bool rx_charging = g_is_charging;
    bool tx_charging = mqtt_get_tx_charging_status();
    
    // 构建JSON payload，增加充电状态字段
    // rx_charging: 0=未充电, 1=充电中
    // tx_charging: 0=未充电, 1=充电中
    char payload[160];  // 增加缓冲区大小以容纳新字段
    snprintf(payload, sizeof(payload),
             "{\"device_id\":\"%s\",\"cmd\":\"INFO_POST\",\"temp\":%.2f,\"rx_battery\":%d,\"tx_battery\":%d,\"rx_charging\":%d,\"tx_charging\":%d,\"time\":%u}",
             MQTT_CLIENT_ID, temperature, rx_battery, smooth_tx_battery,
             rx_charging ? 1 : 0, tx_charging ? 1 : 0, (unsigned)tick);
    
    return mqtt_manager_publish(MQTT_TOPIC_STATUS, MQTT_QOS_STATUS, 0, 
                               (uint8_t *)payload, strlen(payload));
}

/**
 * @brief 发布状态信息（通用接口）
 * @param status 状态JSON字符串
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_status(const char *status)
{
    return mqtt_manager_publish(MQTT_TOPIC_STATUS, MQTT_QOS_STATUS, 0, 
                               (uint8_t *)status, strlen(status));
}

/**
 * @brief 发布报警状态（设备主动上报报警状态）
 * @param alarm_state 报警状态（true=报警中，false=正常）
 * @return true: 发布成功, false: 发布失败
 */
bool mqtt_manager_publish_alarm_state(bool alarm_state)
{
    char payload[128];
    snprintf(payload, sizeof(payload), 
             "{\"device_id\":\"%s\",\"cmd\":\"ALARM_SET\",\"alarm_state\":%d,\"time\":%u}",
             MQTT_CLIENT_ID, alarm_state ? 1 : 0, (unsigned)tick);
    
    return mqtt_manager_publish(MQTT_TOPIC_ALARM, MQTT_QOS_ALARM, 0, 
                               (uint8_t *)payload, strlen(payload));
}

void mqtt_manager_handle_message(mqtt_message_t *message)
{
    if (message == NULL) {
        return;
    }
    
    // 触发消息接收事件
    if (g_event_callback) {
        g_event_callback(MQTT_EVENT_MESSAGE_RECEIVED, message);
    }
}

