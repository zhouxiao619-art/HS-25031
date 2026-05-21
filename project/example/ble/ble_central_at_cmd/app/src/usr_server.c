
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
#include "xc6xxx.h"

#include "xc_head.h"
#include <string.h>

uint8_t srv_user_lid                              = GATT_INVALID_USER_LID;
uint16_t custom_svc_start_hdl                     = GATT_INVALID_HDL;
uint8_t custom_svc_tx_char_notify                 = DISABLE;

static const gatt_att_desc_t custom_server_atts[] = {
    [CUSTOM_SVC_DECL] =
        {
            .uuid = 0x00,
            0x28,
            .info     = GATT_ATT_RD_BIT | ATT_UUID(16),
            .ext_info = 0,
        },
    [CUSTOM_SVC_RX_CHAR_DECL_CHAR] =
        {
            .uuid = 0x03,
            0x28,
            .info     = GATT_ATT_RD_BIT | ATT_UUID(16),
            .ext_info = 0,
        },
    [CUSTOM_SVC_RX_CHAR_VAL] =
        {
            .uuid = CUSTOM_SVC_RX_CHAR_UUID,
            .info = GATT_ATT_WC_BIT | GATT_ATT_RD_BIT | ATT_UUID(128),
            .ext_info =
                GATT_ATT_NO_OFFSET_BIT | CUSTOM_SVC_RX_CHAR_VAL_MAX_LENGTH,
        },
    [CUSTOM_SVC_TX_CHAR_DECL_CHAR] =
        {
            .uuid = 0x03,
            0x28,
            .info     = GATT_ATT_RD_BIT | ATT_UUID(16),
            .ext_info = 0,
        },
    [CUSTOM_SVC_TX_CHAR_VAL] =
        {
            .uuid = CUSTOM_SVC_TX_CHAR_UUID,
            .info = GATT_ATT_N_BIT | ATT_UUID(128),
            .ext_info =
                GATT_ATT_NO_OFFSET_BIT | CUSTOM_SVC_TX_CHAR_VAL_MAX_LENGTH,
        },
    [CUSTOM_SVC_TX_CHAR_CFG] =
        {
            .uuid = 0x02,
            0x29,
            .info     = GATT_ATT_RD_BIT | GATT_ATT_WR_BIT | ATT_UUID(16),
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
    LOGI("[%s] conidx:%d, usr_lid:%d, dummy:%d, status:%d \r\n", __func__,
         conidx, user_lid, dummy, status);
    extern void ble_data_send_callback(void);
    ble_data_send_callback();
}

// This function is called when peer want to read local attribute database
// value.
__STATIC void custom_svc_cb_att_read_get(uint8_t conidx, uint8_t user_lid,
                                         uint16_t token, uint16_t hdl,
                                         uint16_t offset, uint16_t max_length)
{
    uint16_t status;
    uint8_t data[] = {0x12, 0x15, 0x46, 0x62};
    LOGI("[%s] conidx:%d, usr_lid:%d, token:%d, hdl:%d, offset:%d, "
         "max_length:%d \r\n",
         __func__, conidx, user_lid, token, hdl, offset, max_length);
    // Send result to peer device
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
    LOGI("[%s] conidx:%d, usr_lid:%d, token:%d, hdl:%d, offset:%d  \r\n",
         __func__, conidx, user_lid, token, hdl, offset);
    status =
        xc_ble_gatt_srv_write_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_srv_write_cfm error 0x%x", status);
    }
    LOGI("length:%d data:\r\n", length);
    // DUMP_DATA_PRINTF(co_buf_data(p_data), length);
    //  xc_fota_server_write_ind(co_buf_data(p_data), length);
    //  LOGI("hdl=%x  %x\r\n", hdl,
    //  srv_get_hdl_from_att_idx(CUSTOM_SVC_TX_CHAR_CFG));
    if (hdl == srv_get_hdl_from_att_idx(CUSTOM_SVC_TX_CHAR_CFG)) {
        if ((co_buf_data(p_data)[1] == 0) && (co_buf_data(p_data)[0] == 0)) {
            custom_svc_tx_char_notify = DISABLE;
              extern int xc_ble_status_callback(int status);
            xc_ble_status_callback(BLE_EVENT_NTF_DISABLE);
        } else {
            custom_svc_tx_char_notify = ENABLE;
            LOGI("notify test\r\n");
            extern int xc_ble_status_callback(int status);
            xc_ble_status_callback(BLE_EVENT_NTF_ENABLE);
        }
    }
    
    if (hdl == srv_get_hdl_from_att_idx(CUSTOM_SVC_RX_CHAR_VAL))
	{
		extern int xc_ble_data_recv_callback(void *data, uint32_t bytes);
		xc_ble_data_recv_callback(co_buf_data(p_data), length);
	}
}

int ble_send_notify_data(uint8_t *buffer, int length)
{
	slave_send_data(buffer, length, CUSTOM_SVC_TX_CHAR_VAL);
	return 0;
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
    uint8_t custom_svc_uuid[GATT_UUID_128_LEN] = CUSTOM_SVC_UUID;
    status = xc_ble_gatt_user_srv_register(GAP_LE_MTU_MAX, 0, &custom_src_cb,
                                           &srv_user_lid);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_user_srv_register error 0x%x", status);
    }
    status = xc_ble_gatt_service_add(
        srv_user_lid, GATT_UUID_128 << GATT_SVC_UUID_TYPE_LSB, custom_svc_uuid,
        nb_att, NULL, &(custom_server_atts[0]), nb_att, &custom_svc_start_hdl);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("xc_ble_gatt_service_add error 0x%x", status);
    }
    return status;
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
    }
    return status;
}
