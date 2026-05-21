/**
 ****************************************************************************************
 * @file ble_central_data_handler.h
 * @brief 主机侧体温计协议（指令1 模式 / 指令2 MAC 配对）
 ****************************************************************************************
 */
#ifndef BLE_CENTRAL_DATA_HANDLER_H
#define BLE_CENTRAL_DATA_HANDLER_H

#include <stdint.h>

#define BLE_CENTRAL_PKT_SIZE 12

void ble_central_data_handler_set_slave_rx_handle(uint16_t hdl);

void ble_central_data_handler_on_att_val_evt(uint8_t conidx, uint8_t user_lid,
                                             uint16_t token, uint8_t evt_type,
                                             uint16_t hdl, const uint8_t *data,
                                             uint16_t length);

void ble_central_on_gatt_ready(uint8_t conidx);

/** 主机按键长按：向已连接从机发起 CMD2 请求 MAC（不自动执行） */
int ble_central_request_mac_pair(uint8_t conidx);

int ble_central_data_handler_write(uint8_t conidx, const uint8_t *data,
                                   uint16_t len);

int ble_central_send_mode_set(uint8_t conidx, uint8_t mode);

int ble_central_data_handler_send_cmd2_mac_req(uint8_t conidx);

int ble_central_data_handler_send_cmd2_mac_ack(uint8_t conidx);

/** 根据从机 CMD1 模式值同步主机马达与 RGB */
void ble_central_apply_peer_mode(uint8_t mode);

#endif /* BLE_CENTRAL_DATA_HANDLER_H */
