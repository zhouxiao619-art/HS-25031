/*!
 * \file      mqtt_cmd_handler.c
 *
 * \brief     MQTT指令处理模块实现文件
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "mqtt_cmd_handler.h"
#include "mqtt_manager.h"
#include "mqtt_config.h"
#include "scheduler.h"
#include "buzz.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
extern float g_temp_alarm_high ;  // 高温报警阈值，默认37.5°C
extern float g_temp_alarm_low ;   // 低温报警阈值，默认35.0°C
extern uint16_t alarm_mute_time;
extern bool  buzz_enable;
extern bool g_low_temp_alarm_enable;  // 低温报警开关（默认关闭）
/*------------------------------------------------------------------------------------
                                 Private Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                 Private Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 从JSON字符串中提取值（简化版JSON解析）
 * @param json JSON字符串
 * @param key 键名
 * @param value 输出值缓冲区
 * @param value_size 缓冲区大小
 * @return true: 提取成功, false: 提取失败
 */
static bool json_get_value(const char *json, const char *key, char *value, uint16_t value_size)
{
    if (json == NULL || key == NULL || value == NULL) {
        return false;
    }
    
    char search_key[64];
    snprintf(search_key, sizeof(search_key), "\"%s\"", key);
    
    char *pos = strstr(json, search_key);
    if (pos == NULL) {
        return false;
    }
    
    // 查找冒号
    pos = strchr(pos, ':');
    if (pos == NULL) {
        return false;
    }
    pos++;
    
    // 跳过空格
    while (*pos == ' ') pos++;
    
    // 提取值
    uint16_t i = 0;
    if (*pos == '"') {
        // 字符串值
        pos++;
        while (*pos != '"' && *pos != '\0' && i < value_size - 1) {
            value[i++] = *pos++;
        }
    } else {
        // 数值
        while (*pos != ',' && *pos != '}' && *pos != '\0' && *pos != ' ' && i < value_size - 1) {
            value[i++] = *pos++;
        }
    }
    value[i] = '\0';
    
    return (i > 0);
}

/**
 * @brief 处理设置报警范围指令（仅高温阈值；低温由 NVDS/其它逻辑维护，MQTT 不处理 temp_low）
 * @param params 参数字符串（JSON格式，仅 temp_high）
 * @return cmd_result_t 处理结果
 */
static cmd_result_t cmd_set_status(const char *params)
{
    bool has_update = false;
    float temp_high = g_temp_alarm_high;

    char temp_high_str[16];
    if (json_get_value(params, "temp_high", temp_high_str, sizeof(temp_high_str))) {
        float val = atof(temp_high_str);
        if (val >= 0.0f && val <= 99.9f) {
            temp_high = val;
            has_update = true;
        } else {
            return CMD_RESULT_ERROR;
        }
    }

    if (has_update && temp_high <= g_temp_alarm_low) {
        return CMD_RESULT_ERROR;
    }

    if (has_update) {
        g_temp_alarm_high = temp_high;
        return CMD_RESULT_SUCCESS;
    }

    return CMD_RESULT_ERROR;
}

/**
 * @brief 解析JSON格式的指令
 * @param json_str JSON字符串
 * @param cmd 输出的指令结构体
 * @return true: 解析成功, false: 解析失败
 */
static bool mqtt_cmd_parse_json(const char *json_str, mqtt_cmd_t *cmd)
{
    if (json_str == NULL || cmd == NULL) {
        return false;
    }
    
    // 提取指令名称
    if (!json_get_value(json_str, "cmd", cmd->cmd, sizeof(cmd->cmd))) {
        return false;
    }
    
    // 提取参数（整个JSON作为参数）
    strncpy(cmd->params, json_str, sizeof(cmd->params) - 1);
    cmd->params[sizeof(cmd->params) - 1] = '\0';
    
    return true;
}

/**
 * @brief 处理报警状态更新（根据收到的状态更新到本地）
 * @param params 参数字符串（JSON格式，包含alarm_state字段：1=开启，0=关闭）
 * @return cmd_result_t 处理结果
 */
static cmd_result_t cmd_alarm_control(const char *params)
{
    

    
    // 从JSON参数中提取alarm_state
    char alarm_state_str[8];
    if (!json_get_value(params, "alarm_state", alarm_state_str, sizeof(alarm_state_str))) {
        return CMD_RESULT_ERROR;
    }
    
    int alarm_state = atoi(alarm_state_str);
    
    if (alarm_state == 1) {
        // 取消静音   
        alarm_mute_time = 0;  // 清除静音时间
//        printf("alarm_enable\r\n");
        return CMD_RESULT_SUCCESS;
    } else if (alarm_state == 0) {
        // 关闭报警
//        printf("alarm_disable\r\n");
        alarm_mute_time = tick;  // 与 scheduler.c 中 10ms 时基 tick 一致
			  buzz_enable=false;
				buzzer_enable(false);
			  orange_led_touch_off();
        return CMD_RESULT_SUCCESS;
    }
    
    return CMD_RESULT_ERROR;  // 无效的状态值
}

/**
 * @brief 处理低温报警开关设置
 * @param params 参数字符串（JSON格式，支持 low_alarm_enable / alarm_state）
 * @return cmd_result_t 处理结果
 */
static cmd_result_t cmd_low_alarm_set(const char *params)
{
    char enable_str[8] = {0};

    // 优先读取 low_alarm_enable 字段，兼容 alarm_state 字段
    if (!json_get_value(params, "low_alarm_enable", enable_str, sizeof(enable_str))) {
        if (!json_get_value(params, "alarm_state", enable_str, sizeof(enable_str))) {
            return CMD_RESULT_ERROR;
        }
    }

    int enable = atoi(enable_str);
    if (enable != 0 && enable != 1) {
        return CMD_RESULT_ERROR;
    }

    g_low_temp_alarm_enable = (enable == 1);

    // 回传当前低温报警开关状态，便于云端确认配置结果
    char response_json[160];
    snprintf(response_json, sizeof(response_json),
             "{\"device_id\":\"%s\",\"cmd\":\"LOW_ALARM_SET\",\"low_alarm_enable\":%d,\"state\":\"ok\"}",
             MQTT_CLIENT_ID, g_low_temp_alarm_enable ? 1 : 0);
    mqtt_manager_publish_status(response_json);

    return CMD_RESULT_SUCCESS;
}

/**
 * @brief 执行指令
 * @param cmd 指令结构体指针
 * @return cmd_result_t 执行结果
 */
static cmd_result_t mqtt_cmd_execute(mqtt_cmd_t *cmd)
{
    if (cmd == NULL) {
        return CMD_RESULT_ERROR;
    }
    
    // 根据指令类型执行相应操作
    if (strcmp(cmd->cmd, MQTT_CMD_SET_STATUS) == 0) {
        return cmd_set_status(cmd->params);
    } else if (strcmp(cmd->cmd, MQTT_CMD_ALARM_SET) == 0 ) {
        // 统一处理报警控制，根据参数中的alarm_state更新本地状态
        return cmd_alarm_control(cmd->params);
    } else if (strcmp(cmd->cmd, MQTT_CMD_LOW_ALARM_SET) == 0) {
        return cmd_low_alarm_set(cmd->params);
    } else {
        return CMD_RESULT_UNKNOWN;
    }
}

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

void mqtt_cmd_handler_init(void)
{
    // 初始化完成
}

cmd_result_t mqtt_cmd_handler_process(mqtt_message_t *message)
{
    if (message == NULL) {
        return CMD_RESULT_ERROR;
    }

    // 低温报警设置主题可只携带开关参数，不强依赖cmd字段
    if (strstr(message->topic, "/alarm_low_set") != NULL) {
        return cmd_low_alarm_set((char *)message->payload);
    }
    
    // 解析指令
    mqtt_cmd_t cmd;
    if (!mqtt_cmd_parse_json((char *)message->payload, &cmd)) {
        return CMD_RESULT_ERROR;
    }
    
    // 执行指令
    cmd_result_t result = mqtt_cmd_execute(&cmd);
    
    return result;
}

