/**
 ****************************************************************************************
 * @file ble_central_data_handler.c
 ****************************************************************************************
 */

#include "ble_central_data_handler.h"
#include "app_business.h"
#include "app_task.h"
#include "motor_driver.h"
#include "app_business.h"
#include "rgb_led.h"
#include "dbg.h"
#include "gatt.h"
#include "gatt_msg.h"
#include "xc_gatt_client_api.h"
#include "xc_gatt_server_api.h"
#include <string.h>

extern uint8_t get_cli_user_ild(void);

#define THERM_START_FLAG      0xAA
#define THERM_DIR_DOWNLINK    0xE1
#define THERM_DIR_UPLINK      0xE2
#define THERM_CMD_MODE        0x01
#define THERM_CMD_PAIRING     0x02
#define THERM_FLAG_NEED_ACK   0x01
#define THERM_CMD2_MAC_REQ    0x01
#define THERM_CMD2_MAC_RSP    0x00
#define THERM_CMD2_MAC_LEN    6

static uint16_t s_slave_rx_hdl = GATT_INVALID_HDL;

static uint8_t therm_checksum(const uint8_t *d, uint8_t len_excl_chksum)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < len_excl_chksum; i++) {
        sum += d[i];
    }
    return (uint8_t)(sum & 0xFF);
}

static bool therm_validate(const uint8_t *p, uint16_t len)
{
    if (p == NULL || len != BLE_CENTRAL_PKT_SIZE) {
        return false;
    }
    if (p[0] != THERM_START_FLAG) {
        return false;
    }
    return (therm_checksum(p, 11) == p[11]);
}

static bool therm_mac_valid(const uint8_t *mac)
{
    if (mac == NULL) {
        return false;
    }
    bool all_ff = true;
    bool all_00 = true;
    for (uint8_t i = 0; i < THERM_CMD2_MAC_LEN; i++) {
        if (mac[i] != 0xFF) {
            all_ff = false;
        }
        if (mac[i] != 0x00) {
            all_00 = false;
        }
    }
    return !all_ff && !all_00;
}

static void therm_pack_mode(uint8_t *out, uint8_t dir, uint8_t mode)
{
    memset(out, 0, BLE_CENTRAL_PKT_SIZE);
    out[0] = THERM_START_FLAG;
    out[1] = dir;
    out[2] = THERM_CMD_MODE;
    out[3] = THERM_FLAG_NEED_ACK;
    out[4] = mode;
    out[11] = therm_checksum(out, 11);
}

static void therm_pack_cmd2(uint8_t *out, uint8_t dir, uint8_t mac_flag,
                            const uint8_t *mac)
{
    memset(out, 0, BLE_CENTRAL_PKT_SIZE);
    out[0] = THERM_START_FLAG;
    out[1] = dir;
    out[2] = THERM_CMD_PAIRING;
    out[3] = THERM_FLAG_NEED_ACK;
    out[4] = mac_flag;
    if (mac != NULL && mac_flag == THERM_CMD2_MAC_RSP) {
        memcpy(&out[5], mac, THERM_CMD2_MAC_LEN);
    }
    out[11] = therm_checksum(out, 11);
}

void ble_central_data_handler_set_slave_rx_handle(uint16_t hdl)
{
    s_slave_rx_hdl = hdl;
}

static int therm_write_packet(uint8_t conidx, const uint8_t *pkt)
{
    if (s_slave_rx_hdl == GATT_INVALID_HDL) {
        return -1;
    }
    uint16_t status = xc_ble_gatt_cli_write(conidx, get_cli_user_ild(), 0,
                                            GATT_WRITE, s_slave_rx_hdl,
                                            BLE_CENTRAL_PKT_SIZE,
                                            (uint8_t *)pkt);
    return (status == GATT_NO_ERROR) ? 0 : -1;
}

void ble_central_apply_peer_mode(uint8_t mode)
{
    if (app_ble_pairing_indication_active() || !app_peer_mac_is_saved()) {
        return;
    }
    switch (mode) {
    case 0:
        motor_set_mode_force(MOTOR_MODE_CONTINUOUS);
        rgb_led_set_effect(RGB_EFFECT_WHITE_SOLID);
        break;
    case 1:
        motor_set_mode_force(MOTOR_MODE_ALT_1S);
        rgb_led_set_effect(RGB_EFFECT_MOTOR_SYNC_BLUE);
        break;
    case 2:
        motor_set_mode_force(MOTOR_MODE_ALT_500MS);
        rgb_led_set_effect(RGB_EFFECT_MOTOR_SYNC_PINK);
        break;
    case 3:
        motor_set_mode_force(MOTOR_MODE_STANDBY);
        rgb_led_set_effect(RGB_EFFECT_WHITE_SOLID);
        break;
    default:
        return;
    }
    g_app_standby_mode = (mode == 3);
    LOGI("[CENTRAL_DH] apply peer mode=%d motor+rgb\r\n", mode);
}

int ble_central_send_mode_set(uint8_t conidx, uint8_t mode)
{
    uint8_t pkt[BLE_CENTRAL_PKT_SIZE];
    if (mode > 3) {
        return -1;
    }
    therm_pack_mode(pkt, THERM_DIR_DOWNLINK, mode);
    LOGI("[CENTRAL_DH] CMD1 set mode=%d\r\n", mode);
    return therm_write_packet(conidx, pkt);
}

int ble_central_data_handler_send_cmd2_mac_req(uint8_t conidx)
{
    uint8_t pkt[BLE_CENTRAL_PKT_SIZE];
    therm_pack_cmd2(pkt, THERM_DIR_DOWNLINK, THERM_CMD2_MAC_REQ, NULL);
    LOGI("[CENTRAL_DH] CMD2 request peer MAC\r\n");
    return therm_write_packet(conidx, pkt);
}

int ble_central_data_handler_send_cmd2_mac_ack(uint8_t conidx)
{
    uint8_t pkt[BLE_CENTRAL_PKT_SIZE];
    therm_pack_cmd2(pkt, THERM_DIR_DOWNLINK, THERM_CMD2_MAC_RSP, NULL);
    LOGI("[CENTRAL_DH] CMD2 MAC pair ack\r\n");
    return therm_write_packet(conidx, pkt);
}

void ble_central_on_gatt_ready(uint8_t conidx)
{
    (void)conidx;
}

int ble_central_request_mac_pair(uint8_t conidx)
{
    app_ble_pairing_indication_start();
    app_clear_peer_pairing();

    if (conidx == INVALID_DATA) {
        LOGI_ERR("[CENTRAL_DH] CMD2 req: not connected\r\n");
        return -1;
    }
    return ble_central_data_handler_send_cmd2_mac_req(conidx);
}

void ble_central_data_handler_on_att_val_evt(uint8_t conidx, uint8_t user_lid,
                                             uint16_t token, uint8_t evt_type,
                                             uint16_t hdl, const uint8_t *data,
                                             uint16_t length)
{
    uint16_t status;

    (void)hdl;

    if (evt_type == GATT_INDICATE) {
        status = xc_ble_gatt_cli_indicate_cfm(conidx, user_lid, token);
        if (status != GATT_NO_ERROR) {
            LOGI_ERR("[CENTRAL_DH] gatt_cli_indicate_cfm error 0x%x\r\n", status);
        }
    }

    if (data == NULL || evt_type != GATT_NOTIFY) {
        return;
    }

    if (!therm_validate(data, length)) {
        return;
    }

    if (data[1] == THERM_DIR_UPLINK && data[2] == THERM_CMD_MODE) {
        uint8_t mode = data[4];
        if (mode <= 3) {
            LOGI("[CENTRAL_DH] CMD1 mode report from peer: %d\r\n", mode);
            /* 从机按键：同步主机显示与轮询索引，不再回写 CMD1 */
            ble_central_apply_peer_mode(mode);
            app_vibe_sync_from_ble_mode(mode);
            app_ble_suppress_peer_phase_sync();
        }
        return;
    }

    if (data[1] == THERM_DIR_UPLINK && data[2] == THERM_CMD_PAIRING &&
        data[4] == THERM_CMD2_MAC_RSP && therm_mac_valid(&data[5])) {
        LOGI("[CENTRAL_DH] CMD2 peer MAC %02x:%02x:%02x:%02x:%02x:%02x\r\n",
             data[5], data[6], data[7], data[8], data[9], data[10]);
        app_save_peer_mac(&data[5]);
        (void)ble_central_data_handler_send_cmd2_mac_ack(conidx);
        app_ble_pairing_indication_stop();
        app_ble_refresh_service_state();
        app_ble_vibe_on_link_ready();
    }
}

int ble_central_data_handler_write(uint8_t conidx, const uint8_t *data,
                                   uint16_t len)
{
    if (data == NULL || len == 0 || s_slave_rx_hdl == GATT_INVALID_HDL) {
        return -1;
    }
    uint16_t status = xc_ble_gatt_cli_write(conidx, get_cli_user_ild(), 0,
                                            GATT_WRITE, s_slave_rx_hdl, len,
                                            (uint8_t *)data);
    return (status == GATT_NO_ERROR) ? 0 : -1;
}
