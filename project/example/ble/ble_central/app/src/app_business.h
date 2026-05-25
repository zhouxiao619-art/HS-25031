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

// // 静音期时长：30钟 = 1800秒 = 1800个tick（每个tick为1000s）
#define ALARM_MUTE_DURATION 1800  

// 保存“最后一次有效温度（32~50C）”到 NVS 的 tag
// 用于深睡/关机唤醒后显示
#define THERM_NVDS_TAG_LAST_VALID_TEMPERATURE 0xA4
#define THERM_NVDS_LEN_LAST_VALID_TEMPERATURE ((uint8_t)sizeof(float))

/* 温度报警上下限（两个 float：high, low），与 ble_central_data_handler 中变量一致 */
#define THERM_NVDS_TAG_ALARM_RANGE 0xA5
#define THERM_NVDS_LEN_ALARM_RANGE ((uint8_t)(sizeof(float) * 2u))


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
 * @brief 执行业务任务调
 * @note 在主循环中调用
 */
void app_business_task_exec(void);

/**
 * @brief BLE 连接状态更新回调
 * @param connected true：已连接；false：已断开
 *
 * 用于在 BLE 连接时挂起周期设备信息上报任务，
 * 并在断开时恢复周期上报。
 */
void app_ble_connection_update(bool connected);

/** 根据 CMD1 模式值(0/1/2/3)同步本地马达/RGB 及单击档位索引 */
void app_vibe_sync_from_ble_mode(uint8_t mode);

/** 待机标志：切模式时赋值，待机关机任务只读此变量 */
extern volatile bool g_app_standby_mode;

/** 为 true 时允许短按切换震动档位 */
extern volatile bool g_app_vibe_key_enabled;

/** 按配对/连接刷新绿灯提示或震动业务（主从统一入口） */
void app_ble_refresh_service_state(void);

/** 未连接/连接中：白灯闪烁，禁止短按切档 */
void app_ble_vibe_on_waiting(void);

/** 链路就绪：自动进入 CMD1 模式1，允许短按切档 */
void app_ble_vibe_on_link_ready(void);

/** 配对进行中：红灯闪烁，暂停短按切档 */
void app_ble_pairing_indication_start(void);

/** 配对结束：恢复配对前的灯效/按键状态 */
void app_ble_pairing_indication_stop(void);

bool app_ble_pairing_indication_active(void);

/** 从机 CMD1 上行改模式后，短时禁止主机交替震相下发 CMD1（防滞后包拉回旧档） */
void app_ble_suppress_peer_phase_sync(void);

/** 充电仓接入后的仅灯光模式（RGB 按电量配色，3 分钟后熄灭） */
extern volatile bool s_lights_only_mode;

#endif /* _APP_BUSINESS_H_ */
