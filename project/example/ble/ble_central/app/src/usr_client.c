#include "usr_client.h"
#include "app_business.h"
#include "ble_central_data_handler.h"

uint8_t cli_user_lid     = GATT_INVALID_USER_LID;
/* Handle for sending data from the centre to the slave. */
uint16_t cli_tx_hdl      = GATT_INVALID_HDL;
uint16_t cli_rx_hdl      = GATT_INVALID_HDL;
uint16_t cli_ntf_ccc_hdl = GATT_INVALID_HDL;

#define CUSTOM_SVC_UUID_CLI         0xFFF0
#define CUSTOM_SVC_RX_CHAR_UUID_CLI 0xFFF3
#define CUSTOM_SVC_TX_CHAR_UUID_CLI 0xFFF4

uint8_t get_cli_user_ild(void) { return cli_user_lid; }
extern bool connect_idle;
void cli_discover_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy,
                         uint16_t status)
{
    LOGI(
        "[%s] conidx = 0x%x, user_lid = 0x%x, dummy = 0x%x, status = 0x%x \r\n",
        __func__, conidx, user_lid, dummy, status);

    uint16_t cli_cfg = GATT_CCC_START_NTF;
    if (cli_ntf_ccc_hdl == GATT_INVALID_HDL) {
        LOGI_ERR("cli_ntf_ccc_hdl invalid, Notify not enabled\r\n");
    } else {
        status = xc_ble_gatt_cli_write(conidx, get_cli_user_ild(), 0, GATT_WRITE,
                                       cli_ntf_ccc_hdl, 2, (uint8_t *)&cli_cfg);
        LOGI("enable peer Notify CCC hdl=0x%x status=0x%x\r\n",
             cli_ntf_ccc_hdl, status);
    }
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("xc_ble_gatt_cli_write CCC error 0x%x", status);
        app_ble_vibe_on_waiting();
    }
}

void cli_read_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy,
                     uint16_t status)
{
    LOGI(
        "[%s] conidx = 0x%x, user_lid = 0x%x, dummy = 0x%x, status = 0x%x \r\n",
        __func__, conidx, user_lid, dummy, status);
}

void cli_write_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy,
                      uint16_t status)
{
    (void)conidx;
    (void)user_lid;
    (void)dummy;
    connect_idle = true;
    if (status == GATT_NO_ERROR) {
        LOGI("[%s] peer Notify CCC ok, enter linked mode\r\n", __func__);
        app_ble_vibe_on_link_ready();
    } else {
        LOGI_ERR("[%s] peer Notify CCC fail 0x%x\r\n", __func__, status);
        app_ble_vibe_on_waiting();
    }
}

void cli_svc_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t *p_atts)
{
    LOGI("[%s] conidx = 0x%x, user_lid = 0x%x, dummy = 0x%x, hdl = 0x%x \r\n",
         __func__, conidx, user_lid, dummy, hdl);

    uint8_t cursor;
    uint16_t att_handle = GATT_INVALID_HDL;

    // check all attributes
    for (cursor = 0; cursor < nb_att; cursor++) {
        const gatt_svc_att_t *p_att = &(p_atts[cursor]);

        switch (p_att->att_type) {
        case GATT_ATT_PRIMARY_SVC: {
        } break;
        case GATT_ATT_CHAR: {
            att_handle = p_att->info.charac.val_hdl;
        } break;
        case GATT_ATT_VAL: {
            if (gatt_uuid16_comp(p_att->uuid, p_att->uuid_type,
                                 CUSTOM_SVC_RX_CHAR_UUID_CLI)) {
                cli_rx_hdl = att_handle;
                LOGI("cli_rx_hdl=0x%x (write to peer)\r\n", cli_rx_hdl);
            } else if (gatt_uuid16_comp(p_att->uuid, p_att->uuid_type,
                                        CUSTOM_SVC_TX_CHAR_UUID_CLI)) {
                cli_tx_hdl = att_handle;
                LOGI("cli_tx_hdl=0x%x (Notify from peer)\r\n", cli_tx_hdl);
            }
        } break;
        case GATT_ATT_DESC: {
            if (gatt_uuid16_comp(p_att->uuid, p_att->uuid_type,
                                 GATT_DESC_CLIENT_CHAR_CFG) &&
                cli_tx_hdl != GATT_INVALID_HDL) {
                cli_ntf_ccc_hdl = hdl + cursor;
                LOGI("cli_ntf_ccc_hdl=0x%x\r\n", cli_ntf_ccc_hdl);
            }
        } break;
        default: { /* Nothing to do */
        } break;
        }
    }

    ble_central_data_handler_set_slave_rx_handle(cli_rx_hdl);
}

void cli_svc_info_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy,
                     uint16_t start_hdl, uint16_t end_hdl, uint8_t uuid_type,
                     const uint8_t *p_uuid)
{
    LOGI("[%s] conidx = 0x%x, user_lid = 0x%x, start_hdl = 0x%x, end_hdl = "
         "0x%x, uuid[0] = 0x%x, uuid[1] = 0x%x \r\n",
         __func__, conidx, user_lid, start_hdl, end_hdl, p_uuid[0], p_uuid[1]);
}

void cli_read_val_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy,
                     uint16_t hdl, uint16_t offset, co_buf_t *p_data)
{
    uint16_t length = co_buf_data_len(p_data);
    LOGI("[%s] conidx = 0x%x, user_lid = 0x%x, handler = 0x%x, length = "
         "0x%x  data: \r\n",
         __func__, conidx, user_lid, hdl, length);
    // DUMP_DATA_PRINTF(&(co_buf_data(p_data)[0]), length);
}

void cli_val_evt_cb(uint8_t conidx, uint8_t user_lid, uint16_t token,
                    uint8_t evt_type, bool complete, uint16_t hdl,
                    co_buf_t *p_data)
{
    uint16_t status;
    uint16_t length = co_buf_data_len(p_data);

 /*   LOGI("[%s] conidx = 0x%x, user_lid = 0x%x, token = 0x%x  evt_type = \
    0x%x complete  = 0x%x handler = 0x%x, length =  %d  data: \r\n",
         __func__, conidx, user_lid, token, evt_type, complete, hdl, length);
*/         status = xc_ble_gatt_cli_indicate_cfm(conidx, user_lid, token);
/*    for (uint8_t i = 0; i < length; i++) {
        LOGI(" %02x ", co_buf_data(p_data)[i]);
    }
    LOGI("\r\n");
*/
    ble_central_data_handler_on_att_val_evt(
        conidx, user_lid, token, evt_type, hdl,
        (const uint8_t *)co_buf_data(p_data), length);
}

void cli_svc_changed_cb(uint8_t conidx, uint8_t user_lid, bool out_of_sync,
                        uint16_t start_hdl, uint16_t end_hdl)
{
    LOGI("[%s] conidx = 0x%x, user_lid = 0x%x, out_of_sync = 0x%x ,start_hdl = "
         "0x%x, end_hdl = "
         "0x%x \r\n",
         __func__, conidx, user_lid, out_of_sync, start_hdl, end_hdl);
}

static const gatt_cli_cb_t cli_cb = {
    .cb_discover_cmp = cli_discover_cmp_cb,
    .cb_read_cmp     = cli_read_cmp_cb,
    .cb_write_cmp    = cli_write_cmp_cb,
    .cb_svc          = cli_svc_cb,
    .cb_svc_info     = cli_svc_info_cb,
    .cb_att_val      = cli_read_val_cb,
    .cb_att_val_evt  = cli_val_evt_cb,
    .cb_svc_changed  = cli_svc_changed_cb,
};

uint8_t app_cli_register(void)
{
    uint16_t status = 0;
    status          = xc_ble_gatt_user_cli_register(GAP_LE_MTU_MAX, 0, &cli_cb,
                                                    &cli_user_lid);
    if (status != GATT_NO_ERROR) {
        LOGI_ERR("gatt_user_cli_register error 0x%x", status);
    }
    return status;
}

__RAM_EM uint8_t data_test[THROUGHTPUT_SEND_DATA_LEN] = {0x00, 0x01, 0x02,
                                                         0x03};
void send_data(uint8_t conidx)
{
    if (ble_central_data_handler_write(conidx, data_test, sizeof(data_test)) != 0) {
        LOGI_ERR("send_data failed\r\n");
    }
}

void usr_cli_feat_enable(uint8_t conidx)
{
    uint16_t svc_uuid = CUSTOM_SVC_UUID_CLI;
    uint8_t status    = gatt_cli_discover_svc(
        conidx, get_cli_user_ild(), 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true,
        GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t *)&svc_uuid);

    if (status == GATT_NO_ERROR) {
        status = xc_ble_gatt_cli_event_register(conidx, get_cli_user_ild(),
                                                GATT_MIN_HDL, GATT_MAX_HDL);
        if (status != GATT_NO_ERROR) {
            LOGI_ERR("xc_ble_gatt_cli_event_register error 0x%x", status);
        }
    } else {
        LOGI_ERR("gatt_cli_discover_svc error 0x%x", status);
        connect_idle=false;
    }

    //  uint16_t xc_ble_gatt_cli_mtu_exch( conidx, get_cli_user_ild());
}
