/**
 ****************************************************************************************
 *
 * @file ble_data_handler.c
 *
 * @brief 蓝牙业务数据处理接口实现
 *
 * 体温计 BLE 协议：指令1 模式设置、指令2 MAC 配对
 *
 ****************************************************************************************
 */

#include "ble_data_handler.h"
#include "usr_server.h"
//#include "battery_voltage.h"
#include "app_business.h"
#include "app_task.h"
#include "co_utils.h"
#include "gatt.h"
#include "xc_drv_systick.h"
#include "scheduler.h"  // 任务调度系统，用于获取系统时钟
#include "app_business.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#if (NVDS_SUPPORT)
#include "nvds.h"
#endif

// 外部变量声明
extern uint8_t g_battery_level;  // 全局电池电量百分比

/*------------------------------------------------------------------------------------
 * 全局变量
 *------------------------------------------------------------------------------------*/

static uint8_t g_last_reported_battery_level = 0xFF;  // 上次上报的电量值（0xFF表示未上报过）

static uint8_t g_current_mode = BLE_MODE_STANDBY;

#define BLE_MAC_PAIRED_NVDS_TAG 0xA2
#define BLE_MAC_PAIRED_FLAG_LEN 1
static bool g_mac_paired = false;

/*------------------------------------------------------------------------------------
 * 内部函数声明
 *------------------------------------------------------------------------------------*/
static int ble_validate_packet(const uint8_t *data, uint8_t len);


static uint8_t ble_calc_checksum_sum(const uint8_t *data, uint8_t len_no_checksum);
static int ble_pack_mode_frame(uint8_t *packet, uint8_t dir, uint8_t mode);
static void ble_apply_mode(uint8_t mode);
static void ble_clear_mac_paired(void);
static int ble_pack_mac_pair_frame(uint8_t *packet, uint8_t dir,
                                   uint8_t mac_flag, const uint8_t *mac);
static bool ble_mac_is_valid(const uint8_t *mac);
int ble_send_data_to_app(const uint8_t *data, uint8_t len);

/*------------------------------------------------------------------------------------
 * 协议解析和打包实现
 *------------------------------------------------------------------------------------*/

/**
 * @brief 验证协议包格式
 * @param[in] data 数据缓冲区
 * @param[in] len  数据长度
 * @return 0 有效，-1 无效
 */
static int ble_validate_packet(const uint8_t *data, uint8_t len)
{
    if (data == NULL) {
        return -1;
    }

    if (len != BLE_CMD_PACKET_SIZE) {
        printf("[BLE_PROTOCOL] Invalid packet length: %d (expected %d)\r\n",
               len, BLE_CMD_PACKET_SIZE);
        return -1;
    }

    // 检查开始标志
    if (data[0] != BLE_CMD_START_FLAG) {
        printf("[BLE_PROTOCOL] Invalid start flag: 0x%02X (expected 0x%02X)\r\n", data[0], BLE_CMD_START_FLAG);
        return -1;
    }

    // 校验：checksum = sum([0..len-2]) & 0xFF
    uint8_t checksum_expect = ble_calc_checksum_sum(data, (uint8_t)(len - 1));
    uint8_t checksum_recv = data[len - 1];
    if (checksum_expect != checksum_recv) {
        printf("[BLE_PROTOCOL] Invalid checksum: expect 0x%02X recv 0x%02X\r\n",
               checksum_expect, checksum_recv);
        return -1;
    }

    // [1] 允许为 E1/E2（下发/上报），这里只做合法性检查
    if ((data[1] != BLE_CMD_DOWNLINK) && (data[1] != BLE_CMD_UPLINK)) {
        printf("[BLE_PROTOCOL] Invalid dir flag: 0x%02X\r\n", data[1]);
        return -1;
    }

    return 0;
}

/**
 * @brief 手机下发控制命令解析接口实现
 */
void ble_handle_downlink_cmd(const uint8_t *data, uint8_t len)
{
    if (data == NULL || len == 0) {
        printf("[BLE_PROTOCOL] Invalid parameters\r\n");
        return;
    }

//    printf("[BLE_PROTOCOL] Received downlink cmd, len=%d\r\n", len);

    // 验证协议包格式
    if (ble_validate_packet(data, len) != 0) {
        printf("[BLE_PROTOCOL] Packet validation failed\r\n");
        return;
    }

    // 提取应答标志（字节3）
    uint8_t response_flag = data[3];
    // 提取指令类型（字节2）
    uint8_t cmd_type = data[2];
    printf("[BLE_PROTOCOL] Command type: 0x%02X, Response flag: 0x%02X\r\n", cmd_type, response_flag);

    // 根据指令类型处理
    switch (cmd_type) {
    case BLE_CMD_MODE: { // 指令1：模式设置 [4]=0/1/2/3
        if (data[1] != BLE_CMD_DOWNLINK) {
            break;
        }
        if (len != BLE_CMD_PACKET_SIZE) {
            break;
        }
        ble_apply_mode(data[4]);
        printf("[BLE_PROTOCOL] CMD1 mode set to %d\r\n", g_current_mode);
    } break;
    case BLE_CMD_PAIRING: { // 指令2：配对（[4]=1 请求MAC，[4]=0 主机确认）
        if (data[1] != BLE_CMD_DOWNLINK) {
            break;
        }
        if (data[4] == BLE_CMD2_MAC_REQ_FLAG) {
            printf("[BLE_PROTOCOL] CMD2 MAC req from host, clear old pair\r\n");
            app_ble_pairing_indication_start();
            ble_clear_mac_paired();
            (void)ble_mac_pair_reply_to_host_req();
        } else if (data[4] == BLE_CMD2_MAC_RSP_FLAG) {
            g_mac_paired = true;
#if (NVDS_SUPPORT)
            uint8_t paired = 1;
            if (nvds_put(BLE_MAC_PAIRED_NVDS_TAG, BLE_MAC_PAIRED_FLAG_LEN, &paired) != NVDS_OK) {
                printf("[BLE_PROTOCOL] CMD2 MAC paired flag save failed\r\n");
            }
#endif
            printf("[BLE_PROTOCOL] CMD2 MAC pair ack from host, paired=1\r\n");
            app_ble_pairing_indication_stop();
            app_ble_refresh_service_state();
        }
    } break;
    default:
        printf("[BLE_PROTOCOL] Unsupported command type: 0x%02X (len=%d, rsp_flag=%d)\r\n",
               cmd_type, len, response_flag);
        break;
    }
}

static uint8_t ble_calc_checksum_sum(const uint8_t *data, uint8_t len_no_checksum)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < len_no_checksum; i++) {
        sum += data[i];
    }
    return (uint8_t)(sum & 0xFF);
}

static bool ble_mac_is_valid(const uint8_t *mac)
{
    if (mac == NULL) {
        return false;
    }
    bool all_ff = true;
    bool all_00 = true;
    for (uint8_t i = 0; i < BLE_CMD2_MAC_LEN; i++) {
        if (mac[i] != 0xFF) {
            all_ff = false;
        }
        if (mac[i] != 0x00) {
            all_00 = false;
        }
    }
    return !all_ff && !all_00;
}

static int ble_pack_mac_pair_frame(uint8_t *packet, uint8_t dir,
                                   uint8_t mac_flag, const uint8_t *mac)
{
    if (packet == NULL) {
        return -1;
    }
    memset(packet, 0, BLE_CMD_PACKET_SIZE);
    packet[0] = BLE_CMD_START_FLAG;
    packet[1] = dir;
    packet[2] = BLE_CMD_PAIRING;
    packet[3] = BLE_CMD_RESPONSE;
    packet[4] = mac_flag;
    if (mac != NULL && mac_flag == BLE_CMD2_MAC_RSP_FLAG) {
        memcpy(&packet[5], mac, BLE_CMD2_MAC_LEN);
    }
    packet[11] = ble_calc_checksum_sum(packet, 11);
    return 0;
}

void ble_data_handler_init_nvds_state(void)
{
#if (NVDS_SUPPORT)
    uint8_t paired = 0;
    uint8_t len = BLE_MAC_PAIRED_FLAG_LEN;
    if (nvds_get(BLE_MAC_PAIRED_NVDS_TAG, &len, &paired) == NVDS_OK &&
        len == BLE_MAC_PAIRED_FLAG_LEN && paired == 1) {
        g_mac_paired = true;
    } else {
        g_mac_paired = false;
    }
#else
    g_mac_paired = false;
#endif
    printf("[BLE_PROTOCOL] MAC paired flag=%d\r\n", g_mac_paired ? 1 : 0);
}

static int ble_pack_mode_frame(uint8_t *packet, uint8_t dir, uint8_t mode)
{
    if (packet == NULL) {
        return -1;
    }
    memset(packet, 0, BLE_CMD_PACKET_SIZE);
    packet[0] = BLE_CMD_START_FLAG;
    packet[1] = dir;
    packet[2] = BLE_CMD_MODE;
    packet[3] = BLE_CMD_RESPONSE;
    packet[4] = mode;
    packet[11] = ble_calc_checksum_sum(packet, 11);
    return 0;
}

static void ble_clear_mac_paired(void)
{
    g_mac_paired = false;
#if (NVDS_SUPPORT)
    (void)nvds_del(BLE_MAC_PAIRED_NVDS_TAG);
#endif
    app_ble_refresh_service_state();
}

static void ble_apply_mode(uint8_t mode)
{
    if (!ble_is_mac_paired()) {
        printf("[BLE_PROTOCOL] CMD1 ignored (not paired), mode=%d\r\n", mode);
        return;
    }
    if (mode > BLE_MODE_MAX) {
        printf("[BLE_PROTOCOL] CMD1 invalid mode=%d\r\n", mode);
        return;
    }
    g_current_mode = mode;
    app_vibe_sync_from_ble_mode(mode);
}

uint8_t ble_get_current_mode(void)
{
    return g_current_mode;
}

int ble_mode_report_uplink(uint8_t mode)
{
    uint8_t packet[BLE_CMD_PACKET_SIZE];

    if (mode > BLE_MODE_MAX) {
        printf("[BLE_PROTOCOL] CMD1 uplink invalid mode=%d\r\n", mode);
        return -1;
    }
    if (ble_pack_mode_frame(packet, BLE_CMD_UPLINK, mode) != 0) {
        return -1;
    }
    printf("[BLE_PROTOCOL] CMD1 uplink mode=%d -> host\r\n", mode);
    return ble_send_data_to_app(packet, BLE_CMD_PACKET_SIZE);
}

static int ble_mac_pair_send_ex(bool force_on_host_req)
{
    uint8_t packet[BLE_CMD_PACKET_SIZE];

    if (!force_on_host_req && g_mac_paired) {
        printf("[BLE_PROTOCOL] CMD2 MAC skip (already paired)\r\n");
        return 0;
    }
    if (!ble_mac_is_valid(co_default_bdaddr.addr)) {
        printf("[BLE_PROTOCOL] CMD2 MAC invalid\r\n");
        return -1;
    }
    if (ble_pack_mac_pair_frame(packet, BLE_CMD_UPLINK, BLE_CMD2_MAC_RSP_FLAG,
                                co_default_bdaddr.addr) != 0) {
        return -1;
    }
    uint8_t status =
        slave_send_data(packet, BLE_CMD_PACKET_SIZE, CUSTOM_SVC_TX_CHAR_VAL);
    if (status == GATT_NO_ERROR) {
        printf("[BLE_PROTOCOL] CMD2 MAC report sent %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               co_default_bdaddr.addr[0], co_default_bdaddr.addr[1],
               co_default_bdaddr.addr[2], co_default_bdaddr.addr[3],
               co_default_bdaddr.addr[4], co_default_bdaddr.addr[5]);
        return 0;
    }
    printf("[BLE_PROTOCOL] CMD2 MAC report failed: 0x%02X (check Notify CCC)\r\n",
           status);
    return -1;
}

int ble_mac_pair_send(void)
{
    return ble_mac_pair_send_ex(false);
}

int ble_mac_pair_reply_to_host_req(void)
{
    return ble_mac_pair_send_ex(true);
}

int ble_mac_pair_uplink_direct(void)
{
    return ble_mac_pair_send_ex(true);
}

bool ble_is_mac_paired(void)
{
    return g_mac_paired;
}



/**
 * @brief 处理指令2：电池电量查询
 * 查询当前电池电量，根据应答标志决定是否上报给APP
 * @param[in] response_flag 应答标志（0=不应答，1=应答）
 */
static void ble_handle_cmd_battery(uint8_t response_flag)
{
    // 如果应答标志为0，不需要应答
    if (response_flag == 0) {
        printf("[BLE_PROTOCOL] CMD2: Response flag is 0, skip response\r\n");
        return;
    }

    // 获取电池电量
    uint8_t battery_level = read_battery_level();

    // 打包并发送数据
    uint8_t packet[BLE_CMD_PACKET_SIZE];
    if (ble_pack_battery(packet, battery_level) == 0) {
        ble_send_data_to_app(packet, BLE_CMD_PACKET_SIZE);
    }
}

/*------------------------------------------------------------------------------------
 * 协议打包函数实现
 *------------------------------------------------------------------------------------*/
/**
 * @brief 打包电池电量数据上报
 */
int ble_pack_battery(uint8_t *buf, uint8_t battery_level)
{
    if (buf == NULL) {
        return -1;
    }

    // 限制电量范围在1-100
    if (battery_level == 0) {
        battery_level = 1;  // 最小值为1
    } else if (battery_level > 100) {
        battery_level = 100;
    }

    // 按照协议格式打包
    buf[0] = BLE_CMD_START_FLAG;      // 开始标志
    buf[1] = BLE_CMD_UPLINK;          // 上报标志
    buf[2] = BLE_CMD_PAIRING;
    buf[3] = BLE_CMD_RESPONSE;        // 应答
    buf[4] = battery_level;           // 电量(1-100)
    buf[5] = 0;                       // 预留
    buf[6] = 0;                       // 预留
    buf[7] = 0;                       // 预留
    buf[8] = 0;

    printf("[BLE_PROTOCOL] Pack battery: level=%d\r\n", battery_level);
    return 0;
}




/**
 * @brief 通过BLE发送数据到APP
 */
int ble_send_data_to_app(const uint8_t *data, uint8_t len)
{
    if (data == NULL || len != BLE_CMD_PACKET_SIZE) {
        printf("[BLE_PROTOCOL] Invalid send parameters\r\n");
        return -1;
    }

    // 通过usr_server发送数据到TX特征（NOTIFY）
    uint8_t status = slave_send_data((uint8_t *)data, len, CUSTOM_SVC_TX_CHAR_VAL);
    // slave_send_data 返回 GATT_NO_ERROR (0x00) 表示成功，INVALID_DATA (0xFF) 或其他值表示失败
    if (status == GATT_NO_ERROR) {
        printf("[BLE_PROTOCOL] Send data to APP success\r\n");
        return 0;
    } else {
        printf("[BLE_PROTOCOL] Send data to APP failed: 0x%02X\r\n", status);
        return -1;
    }
}



/**
 * @brief 上报所有设备状态到APP
 * 
 * 当蓝牙通知启用后，主动上报所有设备状态：
 * - 指令1：血氧数据
 * - 指令2：电池电量
 * - 指令3：富氧状态
 * - 指令4：体检状态
 * - 指令5：雾化状态
 * - 指令6：界面风格
 */
void ble_report_all_device_status(void)
{
    // 上报电池电量（指令2）
/*    uint8_t battery_level = read_battery_level();
    uint8_t packet[BLE_CMD_PACKET_SIZE];
    if (ble_pack_battery(packet, battery_level) == 0) {
        ble_send_data_to_app(packet, BLE_CMD_PACKET_SIZE);
        g_last_reported_battery_level = battery_level;  // 记录已上报的电量值
        printf("[BLE_PROTOCOL] Report all status: Battery level=%d%%\r\n", battery_level);
    }
*/    
    // TODO: 可以在这里添加其他设备状态的上报
    // - 指令1：血氧数据
    // - 指令3：富氧状态
    // - 指令4：体检状态
    // - 指令5：雾化状态
}

/**
 * @brief 检查电量变化并上报（如果通知已启用）
 * @note 在电量检测任务中调用，检测到电量变化时主动上报
 * @note 使用全局变量 g_battery_level，不需要重复读取电量
 */
void ble_check_and_report_battery_change(void)
{
    // 检查通知是否启用
    extern uint8_t custom_svc_tx_char_notify;
    if (custom_svc_tx_char_notify == 0) {
        return;  // 通知未启用，不上报
    }
    
    // 使用全局变量 g_battery_level（已在 business_task_battery_monitor() 中更新）
    // 不需要重复读取电量
    uint8_t current_battery_level =11;// g_battery_level;
    
    // 检查电量是否发生变化
    if (current_battery_level != g_last_reported_battery_level) {
        // 电量发生变化，主动上报
        uint8_t packet[BLE_CMD_PACKET_SIZE];
        if (ble_pack_battery(packet, current_battery_level) == 0) {
            ble_send_data_to_app(packet, BLE_CMD_PACKET_SIZE);
            g_last_reported_battery_level = current_battery_level;  // 更新已上报的电量值
            printf("[BLE_PROTOCOL] Battery level changed, report: %d%%\r\n", current_battery_level);
        }
    }
}


