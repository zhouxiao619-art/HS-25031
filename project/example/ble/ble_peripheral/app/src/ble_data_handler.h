/**
 ****************************************************************************************
 * @file ble_data_handler.h
 * @brief 体温计 BLE 业务协议（与协议表一致）
 *
 * - 指令1：模式设置（[4]=0/1/2/3，[5..10] 预留）
 * - 指令2：配对（MAC 地址，12 字节）
 ****************************************************************************************
 */

#ifndef _BLE_DATA_HANDLER_H_
#define _BLE_DATA_HANDLER_H_

#include <stdint.h>
#include <stdbool.h>

#define BLE_CMD_START_FLAG     0xAA
#define BLE_CMD_DOWNLINK       0xE1
#define BLE_CMD_UPLINK         0xE2
#define BLE_CMD_RESPONSE       0x01

#define BLE_CMD_MODE           0x01
#define BLE_CMD_PAIRING        0x02

#define BLE_CMD_PACKET_SIZE    12
#define BLE_CMD2_MAC_LEN       6
#define BLE_CMD2_MAC_REQ_FLAG  0x01
#define BLE_CMD2_MAC_RSP_FLAG  0x00

/** CMD1 [4]：0=常震+白常亮，1=1s交替+蓝，2=0.5s交替+粉，3=待机+白常亮 */
#define BLE_MODE_CONTINUOUS    0
#define BLE_MODE_ALT_1S        1
#define BLE_MODE_ALT_500MS     2
#define BLE_MODE_STANDBY       3
#define BLE_MODE_MAX           BLE_MODE_STANDBY

void ble_handle_downlink_cmd(const uint8_t *data, uint8_t len);

int ble_mac_pair_send(void);
int ble_mac_pair_reply_to_host_req(void);
/** 主动上行本机 MAC（长按等；已配对也发送） */
int ble_mac_pair_uplink_direct(void);
int ble_mode_report_uplink(uint8_t mode);
bool ble_is_mac_paired(void);
uint8_t ble_get_current_mode(void);
void ble_data_handler_init_nvds_state(void);

#endif /* _BLE_DATA_HANDLER_H_ */
