/*!
 * \file      mqtt_cmd_handler.h
 *
 * \brief     MQTT指令处理模块头文件
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

#ifndef __MQTT_CMD_HANDLER_H__
#define __MQTT_CMD_HANDLER_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "mqtt_manager.h"
#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
                                    Macros
 -------------------------------------------------------------------------------------*/
// MQTT指令类型定义
#define MQTT_CMD_SET_STATUS              "SET_STATUS"        // 设置高温报警阈值（仅 temp_high）

// 报警控制命令（通过alarm主题下发）
#define MQTT_CMD_ALARM_SET           "ALARM_SET"      // 报警设置
#define MQTT_CMD_LOW_ALARM_SET       "LOW_ALARM_SET"  // 低温报警开关设置

#define MQTT_CMD_INFO_POST           "INFO_POST"      // 信息上报





/*------------------------------------------------------------------------------------
                                    TypeDef
 -------------------------------------------------------------------------------------*/

/**
 * @brief MQTT指令结构体
 */
typedef struct {
    char cmd[32];                       // 指令名称
    char params[96];                    // 指令参数（JSON格式）
} mqtt_cmd_t;

/**
 * @brief 指令处理结果枚举
 */
typedef enum {
    CMD_RESULT_SUCCESS = 0,             // 处理成功
    CMD_RESULT_ERROR,                   // 处理失败
    CMD_RESULT_UNKNOWN                  // 未知指令
} cmd_result_t;

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 初始化MQTT指令处理器
 * @return void
 */
void mqtt_cmd_handler_init(void);

/**
 * @brief 处理MQTT接收到的指令（统一处理cmd和alarm主题的消息）
 * @param message MQTT消息指针
 * @return cmd_result_t 处理结果
 */
cmd_result_t mqtt_cmd_handler_process(mqtt_message_t *message);

#ifdef __cplusplus
}
#endif

#endif /* __MQTT_CMD_HANDLER_H__ */

