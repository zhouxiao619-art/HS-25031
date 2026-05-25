
/**
 ****************************************************************************************
 *
 * @file usr_server.c
 *
 * @brief Custom Server  profile database definitions.
 *
 * Copyright (c) 2022 - 2025, XinChip
 * All rights reserved.p
 *
 ****************************************************************************************
 */
#include "usr_server.h"
#include "app_business.h"
#include "ble_data_handler.h"
#if (BLE_APP_PRESENT)

uint8_t srv_user_lid                                = GATT_INVALID_USER_LID;
uint16_t custom_svc_start_hdl                       = GATT_INVALID_HDL;
uint8_t custom_svc_tx_char_notify                   = DISABLE;

static const gatt_att16_desc_t custom_server_atts[] = {
    [CUSTOM_SVC_DECL] =
        {
            .uuid16   = GATT_DECL_PRIMARY_SERVICE,
            .info     = GATT_ATT_RD_BIT,
            .ext_info = 0,
        },
    [CUSTOM_SVC_RX_CHAR_DECL_CHAR] =
        {
            .uuid16   = GATT_DECL_CHARACTERISTIC,
            .info     = GATT_ATT_RD_BIT,
            .ext_info = 0,
        },
    [CUSTOM_SVC_RX_CHAR_VAL] =
        {
            .uuid16 = CUSTOM_SVC_RX_CHAR_UUID,
            .info   = GATT_ATT_RD_BIT | GATT_ATT_WC_BIT | GATT_ATT_WR_BIT,
            .ext_info =
                GATT_ATT_NO_OFFSET_BIT | CUSTOM_SVC_RX_CHAR_VAL_MAX_LENGTH,
        },
    [CUSTOM_SVC_TX_CHAR_DECL_CHAR] =
        {
            .uuid16   = GATT_DECL_CHARACTERISTIC,
            .info     = GATT_ATT_RD_BIT,
            .ext_info = 0,
        },
    [CUSTOM_SVC_TX_CHAR_VAL] =
        {
            .uuid16 = CUSTOM_SVC_TX_CHAR_UUID,
            .info   = GATT_ATT_RD_BIT | GATT_ATT_N_BIT,
            .ext_info =
                GATT_ATT_NO_OFFSET_BIT | CUSTOM_SVC_TX_CHAR_VAL_MAX_LENGTH,
        },
    [CUSTOM_SVC_TX_CHAR_CFG] =
        {
            .uuid16   = GATT_DESC_CLIENT_CHAR_CFG,
            .info     = GATT_ATT_RD_BIT | GATT_ATT_WR_BIT,
            .ext_info = 0,
        },
};

uint8_t slave_send_data(uint8_t *data, uint8_t len, uint8_t att_idx);

uint16_t srv_get_hdl_from_att_idx(uint8_t idx)
{
    return custom_svc_start_hdl + idx;
}

// This function is called when GATT server user has initiated event send to
// peer device or if an error occurs.
__STATIC void custom_svc_cb_event_sent(uint8_t conidx, uint8_t user_lid,
                                       uint16_t dummy, uint16_t status)
{
 /*   LOGI("[%s] conidx:%d, usr_lid:%d, dummy:%d, status:%d \r\n", __func__,
         conidx, user_lid, dummy, status);
*/}

// This function is called when peer want to read local attribute database
// value.
__STATIC void custom_svc_cb_att_read_get(uint8_t conidx, uint8_t user_lid,
                                         uint16_t token, uint16_t hdl,
                                         uint16_t offset, uint16_t max_length)
{
    uint16_t status;
    uint8_t data[512] = {0x12, 0x15, 0x46, 0x62};
/*   LOGI("[%s] conidx:%d, usr_lid:%d, token:%d, hdl:%d, offset:%d, "
         "max_length:%d \r\n",
         __func__, conidx, user_lid, token, hdl, offset, max_length);
 */   // Send result to peer device
    status = xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      sizeof(data), sizeof(data), data);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_srv_read_cfm error 0x%x", status);
    }
}

// This function is called during a write procedure to modify attribute handle.
__STATIC void custom_svc_cb_att_val_set(uint8_t conidx, uint8_t user_lid,
                                        uint16_t token, uint16_t hdl,
                                        uint16_t offset, co_buf_t *p_data)
{
    uint16_t length = co_buf_data_len(p_data);
    uint16_t status;
 /*   LOGI("[%s] conidx:%d, usr_lid:%d, token:%d, hdl:%d, offset:%d  \r\n",
         __func__, conidx, user_lid, token, hdl, offset);
*/    status =
        xc_ble_gatt_srv_write_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_srv_write_cfm error 0x%x", status);
    }
 //   LOGI("length:%d data:\r\n", length);
    //    DUMP_DATA_PRINTF(&(co_buf_data(p_data)[0]), length);
    if (hdl == srv_get_hdl_from_att_idx(CUSTOM_SVC_TX_CHAR_CFG)) {
        if ((co_buf_data(p_data)[0] == 0) && (co_buf_data(p_data)[1] == 0)) {
            LOGI("notify DISABLE\r\n");
            custom_svc_tx_char_notify = DISABLE;
            app_ble_vibe_on_waiting();
        } else {
            LOGI("notify ENABLE\r\n");
            custom_svc_tx_char_notify = ENABLE;
            app_ble_vibe_on_link_ready();
        }
    } else if (hdl == srv_get_hdl_from_att_idx(CUSTOM_SVC_RX_CHAR_VAL)) {
        // 手机写入 RX 特征 -> 下发控制帧
        uint8_t *rx_data = (uint8_t *)co_buf_data(p_data);
        uint8_t rx_len = (uint8_t)length;
 //       LOGI("RX write: len=%d\r\n", rx_len);
        ble_handle_downlink_cmd(rx_data, rx_len);
    }
}

static const gatt_srv_cb_t custom_src_cb = {
    .cb_event_sent   = custom_svc_cb_event_sent,
    .cb_att_read_get = custom_svc_cb_att_read_get,
    .cb_att_val_set  = custom_svc_cb_att_val_set,
};

uint8_t custom_svc_add(void)
{
    int nb_att = sizeof(custom_server_atts) / sizeof(custom_server_atts[0]);
    uint16_t status;
    uint16_t custom_svc_uuid = CUSTOM_SVC_UUID;
    status =
        xc_ble_gatt_user_srv_register(133, 0, &custom_src_cb, &srv_user_lid);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_user_srv_register error 0x%x", status);
    }
    status = xc_ble_gatt_service16_add(
        srv_user_lid, GATT_UUID_16 << GATT_SVC_UUID_TYPE_LSB, custom_svc_uuid,
        nb_att, NULL, &(custom_server_atts[0]), nb_att, &custom_svc_start_hdl);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_service16_add error 0x%x", status);
    }
    return status;
}

bool usr_server_link_ready(void)
{
    struct app_env_tag *app_env = get_app_env();
    return (app_env->slave_connected && custom_svc_tx_char_notify);
}

uint8_t slave_send_data(uint8_t *data, uint8_t len, uint8_t att_idx)
{
    uint16_t status             = INVALID_DATA;
    struct app_env_tag *app_env = get_app_env();
    if (app_env->slave_connected && custom_svc_tx_char_notify) {
        status = xc_ble_gatt_srv_notify(app_env->slave_conidx, srv_user_lid, 0,
                                        srv_get_hdl_from_att_idx(att_idx), len,
                                        data);
        if (status != GATT_NO_ERROR) {
            LOGI_ERR("gatt_srv_notify error 0x%x", status);
        }
    } else {
        LOGI_ERR("slave_send_data skip: conn=%d notify=%d\r\n",
                 app_env->slave_connected ? 1 : 0,
                 custom_svc_tx_char_notify ? 1 : 0);
    }
    return status;
}
#endif // (BLE_APP_PRESENT)
