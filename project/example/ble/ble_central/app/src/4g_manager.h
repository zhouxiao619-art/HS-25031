/*!
 * \file      4g_manager.h
 *
 * \brief     4G模块管理头文件 - 负责4G模块初始化和网络连接
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

 #ifndef __4G_MANAGER_H__
 #define __4G_MANAGER_H__
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 /*-----------------------------------------------------------------------------------
                                    INCLUDE HEADE FILES
  ------------------------------------------------------------------------------------*/
 #include "xc6xxx.h"
 #include "uart_driver.h"
 #include <stdint.h>
 #include <stdbool.h>
 
 /*------------------------------------------------------------------------------------
                                     Macros
  -------------------------------------------------------------------------------------*/
 #define APN_MOBILE              "CMNET"                 // 移动网络APN（或CMIOT）
 #define APN_UNICOM              "3GNET"                  // 联通网络APN
 #define APN_DEFAULT             APN_MOBILE              // 默认APN
 
 #define AT_RESPONSE_BUFFER_SIZE 256                     // AT响应缓冲区大小
 #define AT_CMD_BUFFER_SIZE      128                     // AT命令缓冲区大小
 #define AT_TIMEOUT_MS           10000                   // AT指令默认超时（毫秒）
 
 /*------------------------------------------------------------------------------------
                                     TypeDef
  -------------------------------------------------------------------------------------*/
 
 /**
  * @brief 4G模块状态枚举
  */
typedef enum {
    G4_STATE_IDLE = 0,                  // 空闲状态
    G4_STATE_INITIALIZING,              // 初始化中
    G4_STATE_CHECKING_SIM,              // 检查SIM卡
    G4_STATE_CHECKING_SIGNAL,           // 检查信号强度
    G4_STATE_CHECKING_NETWORK,          // 检查网络注册
    G4_STATE_GETTING_SN,                // 获取模块SN
    G4_STATE_CLOSING_BEFORE_DIAL,       // 拨号前关闭已存在的连接
    G4_STATE_DIALING,                   // 拨号中
    G4_STATE_CONNECTED,                 // 已连接（获得IP）
    G4_STATE_DISCONNECTING,             // 断开连接中
    G4_STATE_ERROR                      // 错误状态
} g4_state_t;
 
 /**
  * @brief 4G事件类型枚举
  */
 typedef enum {
     G4_EVENT_INIT_SUCCESS,              // 初始化成功
     G4_EVENT_INIT_FAILED,                // 初始化失败
     G4_EVENT_NETWORK_CONNECTED,          // 网络连接成功
     G4_EVENT_NETWORK_DISCONNECTED,       // 网络断开
     G4_EVENT_IP_ASSIGNED,                // 获得IP地址
     G4_EVENT_ERROR                       // 错误事件
 } g4_event_t;
 
 /**
  * @brief 网络信息结构体
  */
 typedef struct {
     uint8_t signal_strength;             // 信号强度（0-31）
     uint8_t network_registered;          // 网络注册状态（0=未注册，1=已注册）
     char ip_address[16];                 // IP地址
     bool is_connected;                    // 是否已连接
 } g4_network_info_t;
 
/**
 * @brief 4G管理器结构体
 */
typedef struct {
    g4_state_t state;                   // 当前状态
    g4_network_info_t network_info;      // 网络信息
    char apn[32];                        // 当前使用的APN
    char sn[32];                         // 4G模块SN序列号
    uint32_t last_at_time;               // 上次AT指令时间
    bool waiting_response;                // 等待响应标志
    char response_buffer[AT_RESPONSE_BUFFER_SIZE];  // 响应缓冲区
    uint16_t response_len;               // 响应长度
    uint8_t retry_count;                 // 重试计数
} g4_manager_t;
 
 /**
  * @brief 4G事件回调函数类型
  */
 typedef void (*g4_event_callback_t)(g4_event_t event, void *data);
 
 /*------------------------------------------------------------------------------------
                                  Global Variables
  -------------------------------------------------------------------------------------*/
 extern g4_manager_t g_g4_manager;
 
 /*------------------------------------------------------------------------------------
                                 Exported Functions
  -------------------------------------------------------------------------------------*/
 
 /**
  * @brief 初始化4G管理器
  * @param callback 事件回调函数（可为NULL）
  * @return void
  */
 void g4_manager_init(g4_event_callback_t callback);
 
 /**
  * @brief 4G管理器主循环处理函数（需在主循环中定期调用）
  * @return void
  */
 void g4_manager_process(void);
 
 /**
  * @brief 启动4G模块初始化流程
  * @return true: 启动成功, false: 启动失败
  */
 bool g4_manager_start(void);
 
 /**
  * @brief 连接网络（拨号获取IP）
  * @param apn APN名称（可为NULL，使用默认APN）
  * @return true: 启动成功, false: 启动失败
  */
 bool g4_manager_connect(void);
 
 /**
  * @brief 断开网络连接
  * @return void
  */
 void g4_manager_disconnect(void);
 
 /**
  * @brief 检查网络是否已连接
  * @return true: 已连接, false: 未连接
  */
 bool g4_manager_is_connected(void);
 
 /**
  * @brief 获取当前网络信息
  * @param info 网络信息结构体指针
  * @return void
  */
 void g4_manager_get_network_info(g4_network_info_t *info);
 
 /**
  * @brief 获取4G模块当前状态
  * @return g4_state_t 当前状态
  */
 g4_state_t g4_manager_get_state(void);
 
 /**
  * @brief 检查SIM卡状态
  * @return true: SIM卡就绪, false: SIM卡未就绪
  */
 bool g4_manager_check_sim(void);
 
 /**
  * @brief 查询信号强度
  * @return uint8_t 信号强度（0-31，99表示未知）
  */
 uint8_t g4_manager_get_signal_strength(void);
 
 /**
  * @brief 查询网络注册状态
  * @return uint8_t 注册状态（0=未注册，1=已注册，5=漫游）
  */
 uint8_t g4_manager_get_network_status(void);
 
/**
 * @brief 发送AT指令（同步方式，等待响应）
 * @param cmd AT指令字符串
 * @param timeout_ms 超时时间（毫秒）
 * @param response 响应缓冲区（可为NULL）
 * @param response_size 缓冲区大小
 * @return true: 收到OK响应, false: 超时或错误
 */
bool g4_manager_send_at_cmd(const char *cmd, uint32_t timeout_ms, 
                            char *response, uint16_t response_size);

/**
 * @brief 获取4G模块SN序列号
 * @param sn 输出的SN缓冲区
 * @param sn_size 缓冲区大小
 * @return true: 获取成功, false: 获取失败或SN未初始化
 */
bool g4_manager_get_sn(char *sn, uint16_t sn_size);

#ifdef __cplusplus
}
#endif

#endif /* __4G_MANAGER_H__ */
 