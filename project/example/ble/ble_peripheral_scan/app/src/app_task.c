/**
 ****************************************************************************************
 *
 * @file app_task.c
 *
 * @brief RW APP Task implementation
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */
#include "rwip_config.h"
#if (BLE_APP_PRESENT)
#include "app_sec.h"
#include "app_task.h" // Application Manager Task API
#include "lld_int.h"
#include "usr_server.h"
#include "xc_gatt_client_api.h"
#include "reg_ipcore.h"
extern struct ADV_INFO adv_info;
extern struct lld_env_tag lld_env;
/// Application Task Descriptor
const struct ke_task_desc TASK_DESC_APP;
/// Application Environment Structure
struct app_env_tag app_env = {
    .adv_actv_idx    = INVALID_DATA,
    .slave_conidx    = INVALID_DATA,
    .slave_connected = false,

};

struct app_env_tag *get_app_env(void) { return &app_env; }


static uint8_t gapc_callback(ke_msg_id_t const msgid, void const *param,
                             ke_task_id_t const dest_id,
                             ke_task_id_t const src_id);

static uint8_t gapm_callback(ke_msg_id_t const msgid, void const *param,
                             ke_task_id_t const dest_id,
                             ke_task_id_t const src_id);

extern uint8_t custom_svc_tx_char_notify ;

void app_init()	
{
    // Reset the application manager environment
    memset(&app_env, 0, sizeof(app_env));
    // Create APP task
    ke_task_create(TASK_APP, &TASK_DESC_APP);
    // Initialize Task state
    ke_state_set(TASK_APP, APP_INIT);
#if (NVDS_SUPPORT)
    // Get the Device Name to add in the Advertising Data (Default one or NVDS
    // one)
    // app_env.dev_name_len = APP_DEVICE_NAME_MAX_LEN;
    // if (nvds_get(NVDS_TAG_DEVICE_NAME, &(app_env.dev_name_len),
    // app_env.dev_name) != NVDS_OK)
#endif //(NVDS_SUPPORT)
    {
        // Get default Device Name (No name if not enough space)
        memcpy(app_env.dev_name, APP_DFLT_DEVICE_NAME,
               APP_DFLT_DEVICE_NAME_LEN);
        app_env.dev_name_len = APP_DFLT_DEVICE_NAME_LEN;
    }
    // Reset the stack
    xc_ble_gapm_reset();
}

uint8_t app_get_dev_name(uint8_t *name)
{
    if ((app_env.dev_name_len > 0) &&
        (app_env.dev_name_len <= APP_DEVICE_NAME_MAX_LEN) && (name != NULL)) {
        // copy name to provided pointer
        memcpy(name, app_env.dev_name, APP_DFLT_DEVICE_NAME_LEN);
        // return name length
        return app_env.dev_name_len;
    } else {
        return 0;
    }
}

void app_set_dev_name(uint8_t *name, uint8_t name_len)
{
    if ((name_len > 0) && (name_len <= APP_DEVICE_NAME_MAX_LEN) &&
        (name != NULL)) {
        memcpy(app_env.dev_name, name, name_len);
        app_env.dev_name_len = name_len;
    }
}

// adv
void app_create_advertising(void)
{
    if (app_env.adv_state == APP_ADV_STATE_IDLE) {
        struct gapm_activity_create_adv_cmd param = {0};
        param.own_addr_type                       = GAPM_STATIC_ADDR;
        param.adv_param.type                      = GAPM_ADV_TYPE_LEGACY;
        param.adv_param.disc_mode                 = GAPM_ADV_MODE_GEN_DISC;
        param.adv_param.prop                  = GAPM_ADV_PROP_UNDIR_CONN_MASK;
        param.adv_param.max_tx_pwr            = APP_MAX_TX_POWER;
        param.adv_param.filter_pol            = ADV_ALLOW_SCAN_ANY_CON_ANY;
        param.adv_param.prim_cfg.adv_intv_min = APP_ADV_INT_MIN;
        param.adv_param.prim_cfg.adv_intv_max = APP_ADV_INT_MAX;
        param.adv_param.prim_cfg.chnl_map     = APP_ADV_CHMAP;
        param.adv_param.prim_cfg.phy          = GAP_PHY_1MBPS;

        xc_ble_advertise_create(&param);
        app_env.adv_state = APP_ADV_STATE_STARTING;
    }
}

void app_set_adv_data(void)
{
    if (app_env.adv_state == APP_ADV_STATE_STARTING) {
        uint8_t adv_data[ADV_DATA_MAX_LENGTH] = {0};
        adv_data[0]                           = APP_DFLT_DEVICE_NAME_LEN + 1;
        adv_data[1]                           = GAP_AD_TYPE_COMPLETE_NAME;
        memcpy(&adv_data[2], APP_DFLT_DEVICE_NAME, APP_DFLT_DEVICE_NAME_LEN);
        xc_ble_set_adv_data(app_env.adv_actv_idx, APP_DFLT_DEVICE_NAME_LEN + 2,
                            adv_data);
		
        adv_info.name_length= APP_SINGLEOTA_DEVICE_NAME_LEN;
        memcpy(&adv_info.name,APP_SINGLEOTA_DEVICE_NAME,APP_SINGLEOTA_DEVICE_NAME_LEN);
        app_env.adv_state = APP_ADV_STATE_SETTING_ADV_DATA;
	}
}

void app_set_scan_rsp_data(void)
{
    if (app_env.adv_state == APP_ADV_STATE_SETTING_ADV_DATA) {
        uint8_t scan_rsp_data[ADV_DATA_MAX_LENGTH] = {0};
        scan_rsp_data[0]                           = MANUFACTURER_DATA_LEN + 1;
        scan_rsp_data[1] = GAP_AD_TYPE_MANU_SPECIFIC_DATA;
        memcpy(&scan_rsp_data[2], MANUFACTURER_DATA, MANUFACTURER_DATA_LEN);
        xc_ble_set_scan_rsp_data(app_env.adv_actv_idx,
                                 MANUFACTURER_DATA_LEN + 2, scan_rsp_data);
        app_env.adv_state = APP_ADV_STATE_SETTING_SCAN_RSP_DATA;
    }
}

void app_start_advertising(void)
{
    if (app_env.adv_state == APP_ADV_STATE_SETTING_ADV_DATA ||
        app_env.adv_state == APP_ADV_STATE_SETTING_SCAN_RSP_DATA ||
        app_env.adv_state == APP_ADV_STATE_STOPPED) {
        struct gapm_activity_start_cmd param = {0};
        param.actv_idx                       = app_env.adv_actv_idx;
        param.u_param.adv_add_param.duration = ADV_DURATION;

        xc_ble_advertise_start(&param);
        app_env.adv_state = APP_ADV_STATE_STARTING;
    }
}
#if APP_SCAN_FUNCTION
// scan
void app_create_scan(void)
{
    if(app_env.scan_state == APP_SCAN_STATE_IDLE)
    {
        struct gapm_activity_create_cmd param =
        {
            .own_addr_type = GAPM_STATIC_ADDR,
        };
        xc_ble_scan_create(&param);
        app_env.scan_state = APP_SCAN_STATE_CREATING;
        app_env.scan_actv_idx = 0x1;
    }
}


void app_start_scan(void)
{
    if (app_env.scan_state == APP_SCAN_STATE_CREATING || app_env.scan_state == APP_SCAN_STATE_STOPPED ||
        app_env.scan_state == APP_SCAN_STATE_STOPPING) {
        struct gapm_activity_start_cmd scan_param = {0};
        struct gapm_scan_param *param             = &scan_param.u_param.scan_param;
        scan_param.actv_idx                       = app_env.scan_actv_idx;
        param->type                               = GAPM_SCAN_TYPE_OBSERVER;
        param->prop                               = GAPM_SCAN_PROP_PHY_1M_BIT;
        param->dup_filt_pol                       = GAPM_DUP_FILT_DIS;
        param->scan_param_1m.scan_intv            =20; // 0.625 ms
        param->scan_param_1m.scan_wd              =20; // 0.625 ms
        param->duration                           = 0;
        printf("xc_ble_scan_start\n");
        xc_ble_scan_start(&scan_param);
        app_env.scan_state = APP_SCAN_STATE_STARTING;
    }
}


void app_stop_scanning(void)
{
    if(app_env.scan_state == APP_SCAN_STATE_STARTING)
    {
        xc_ble_activity_stop(app_env.scan_actv_idx);
        app_env.scan_state = APP_SCAN_STATE_STOPPING;
    }
}
#endif //APP_SCAN_FUNCTION
void app_stop_advertising(void)
{
    if (app_env.adv_state == APP_ADV_STATE_STARTING) {
        xc_ble_activity_stop(app_env.adv_actv_idx);
        app_env.adv_state = APP_ADV_STATE_STOPPING;
    }
}
void app_delete_advertising(void)
{
    if (app_env.adv_state == APP_ADV_STATE_STOPPED) {
        printf("app_delete_advertising\n");
        xc_ble_activity_delete(app_env.adv_actv_idx);
        app_env.adv_state = APP_ADV_STATE_IDLE;
    }
}

static uint8_t
app_get_handler(const struct app_subtask_handlers *handler_list_desc,
                ke_msg_id_t msgid, void *p_param, ke_task_id_t src_id)
{
    // Counter
    uint8_t counter;
    // Get the message handler function by parsing the message table
    for (counter = handler_list_desc->msg_cnt; 0 < counter; counter--) {
        struct ke_msg_handler handler = (struct ke_msg_handler)(
            *(handler_list_desc->p_msg_handler_tab + counter - 1));
        if ((handler.id == msgid) || (handler.id == KE_MSG_DEFAULT_HANDLER)) {
            // If handler is NULL, message should not have been received in this
            // state
            ASSERT_ERR(handler.func);
            return (uint8_t)(handler.func(msgid, p_param, TASK_APP, src_id));
        }
    }

    // If we are here no handler has been found, drop the message
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of all messages sent from the lower layers to the
 *application
 * @param[in] msgid     Id of the message received.
 * @param[in] p_param   Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int app_msg_handler(ke_msg_id_t const msgid, void *p_param,
                           ke_task_id_t const dest_id,
                           ke_task_id_t const src_id)
{
    // Retrieve identifier of the task from received message
    ke_task_id_t src_task_id = MSG_T(msgid);
    // Message policy
    uint8_t msg_pol          = KE_MSG_CONSUMED;
    switch (src_task_id) {
    case TASK_ID_GAPM: {
        msg_pol = gapm_callback(msgid, p_param, dest_id, src_id);
    } break;
    case TASK_ID_GAPC: {
        if ((msgid >= GAPC_BOND_CMD) && (msgid <= GAPC_BOND_DATA_UPDATE_IND)) {
#if ((BLE_HOST_SUPPORT_SMP))
            // Call the Security Module
            msg_pol =
                app_get_handler(&app_sec_handlers, msgid, p_param, src_id);
#endif
        } else {
            msg_pol = gapc_callback(msgid, p_param, dest_id, src_id);
        }

    } break;
    case TASK_ID_GATT: {

    } break;
#if (BLE_APP_HT)
    case (TASK_ID_HTPT): {
        // Call the Health Thermometer Module
        msg_pol = app_get_handler(&app_ht_handlers, msgid, p_param, src_id);
    } break;
#endif //(BLE_APP_HT)

#if (BLE_APP_DIS)
    case (TASK_ID_DISS): {
        // Call the Device Information Module
        msg_pol = app_get_handler(&app_dis_handlers, msgid, p_param, src_id);
    } break;
#endif //(BLE_APP_DIS)

#if (BLE_APP_HID)
    case (TASK_ID_HOGPD): {
        // Call the HID Module
        msg_pol = app_get_handler(&app_hid_handlers, msgid, p_param, src_id);
    } break;
#endif //(BLE_APP_HID)
    default:
        break;
    }
    return (msg_pol);
}

/**
 ****************************************************************************************
 * @brief Handles GAP manager command complete events.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] p_param   Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 ****************************************************************************************
 */
// const struct le_features llm_local_le_feats_app =
//     {{ 0x3, 0x40, 0x0, 0x0,
//        0x0, 0x0, 0x0, 0x0 }};
// void app_features_get(struct le_features *feats)
// {
//     uint8_t byte_nb, bit_nb;
//		
//     memcpy(&feats->feats[0], &llm_local_le_feats_app.feats[0], (0x08));
// 		LOGI("app_features_get\n");

// }
static void gapm_cmp_evt(ke_msg_id_t const msgid,
                         struct gapm_cmp_evt const *p_param,
                         ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    LOGI(" app gapm_cmp_evt operation:0x%02x, status :0x%02x\r\n",
         p_param->operation, p_param->status);
    if (p_param->status == GAP_ERR_NO_ERROR) {
        switch (p_param->operation) {
        // Reset completed
        case GAPM_RESET: {
            struct gapm_set_dev_config_cmd cfg_param = {
#if APP_SCAN_FUNCTION
                    .role               = GAP_ROLE_PERIPHERAL | GAP_ROLE_OBSERVER,
#else
                    .role               = GAP_ROLE_PERIPHERAL,
#endif
                .sugg_max_tx_octets = BLE_MAX_OCTETS,
                // .sugg_max_tx_time   = BLE_MAX_TIME,
                .sugg_max_tx_time   = 2120,
            //                .pairing_mode       = GAPM_PAIRING_DISABLE,

#if (BLE_SEC_CON)
                .pairing_mode = GAPM_PAIRING_SEC_CON,
#else  // (BLE_SEC_CON)
                .pairing_mode = GAPM_PAIRING_LEGACY,
#endif // (BLE_SEC_CON)

            };
            xc_ble_set_dev_config(&cfg_param);
            lld_env.dft_slave_md = 0;
            #if (CONN_EVENT_NOT_RUN_XIP == 3)
			((*(volatile uint32_t *)(0x53000050)) = (0<<15) | (0x7<<8) | (1<< 7) | (0x3 << 0));
            #endif // (CONN_EVENT_NOT_RUN_XIP == 3)
//            rom_env.llm_le_features_get = app_features_get;
            #if (SLAVE_SEND_TEST_DATA)
            ke_timer_set(SLAVE_SEND_TEST_DATA_TIMER, TASK_APP, 1000);
            #endif // (SLAVE_SEND_TEST_DATA)
        } break;
        case GAPM_SET_DEV_CONFIG: {
            if(!custom_svc_add())
            {
                app_create_advertising();
#if APP_SCAN_FUNCTION
              app_create_scan();
#endif
            }
        } break;
        case GAPM_SET_ADV_DATA: {
            app_start_advertising();
        } break;
            case GAPM_START_ACTIVITY:            //64
            {
#if APP_SCAN_FUNCTION			
                app_start_scan();
#endif
            }
            break;
        case GAPM_STOP_ACTIVITY: {
            app_delete_advertising();
        } break;
        case GAPM_DELETE_ACTIVITY: {
        } break;
        case GAPM_CREATE_ADV_ACTIVITY:
            break;
        default:
            break;
        }
    } else {
        ASSERT_ERR(0);
    }
}

static void gapc_get_device_info_req_ind(
    ke_msg_id_t const msgid, struct gapc_get_dev_info_req_ind const *param,
    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint8_t conidx                   = KE_IDX_GET(src_id);
    struct gapc_get_dev_info_cfm *pcfm = NULL;
    switch (param->req) {
    case GAPC_DEV_NAME: {
        pcfm = KE_MSG_ALLOC_DYN(
            GAPC_GET_DEV_INFO_CFM, KE_BUILD_ID(TASK_GAPC, conidx), TASK_APP,
            gapc_get_dev_info_cfm, DEVICE_NAME_MAX_LEN);
        pcfm->req                    = param->req;
        pcfm->token                  = param->token;
        pcfm->status                 = GAP_ERR_NO_ERROR;
        pcfm->info.name.value_length = app_get_dev_name(pcfm->info.name.value);
    } break;

    case GAPC_DEV_APPEARANCE: {
        pcfm = KE_MSG_ALLOC_DYN(
            GAPC_GET_DEV_INFO_CFM, KE_BUILD_ID(TASK_GAPC, conidx), TASK_APP,
            gapc_get_dev_info_cfm, 0);
        pcfm->req             = param->req;
        pcfm->info.appearance = DEV_APPEARANCE;
        pcfm->token           = param->token;
        pcfm->status          = GAP_ERR_NO_ERROR;
    } break;

    case GAPC_DEV_SLV_PREF_PARAMS: {
        pcfm = KE_MSG_ALLOC_DYN(
            GAPC_GET_DEV_INFO_CFM, KE_BUILD_ID(TASK_GAPC, conidx), TASK_APP,
            gapc_get_dev_info_cfm, 0);
        pcfm->req                                = param->req;
        pcfm->info.slv_pref_params.con_intv_min  = BLE_UAPDATA_MIN_INTVALUE;
        // Slave preferred Connection interval Max
        pcfm->info.slv_pref_params.con_intv_max  = BLE_UAPDATA_MAX_INTVALUE;
        // Slave preferred Connection latency
        pcfm->info.slv_pref_params.slave_latency = BLE_UAPDATA_LATENCY;
        // Slave preferred Link supervision timeout
        pcfm->info.slv_pref_params.conn_timeout  = BLE_UAPDATA_TIMEOUT;
        pcfm->token                              = param->token;
        pcfm->status                             = GAP_ERR_NO_ERROR;
    } break;
    default:
        break;
    }
    if (pcfm) {
        xc_ble_get_dev_info_cfm(conidx, pcfm);
    }
}

static void gapm_profile_add_ind(ke_msg_id_t const msgid, void const *param,
                                 ke_task_id_t const dest_id,
                                 ke_task_id_t const src_id)
{
    struct gapm_profile_added_ind *p_param =
        (struct gapm_profile_added_ind *)param;
    // Current State
    ke_state_t state = ke_state_get(dest_id);
    LOGI("gapm_profile_add_ind profile_task_id:0x%x,state=0x%x\r\n",
         p_param->prf_task_id, state);
    switch (p_param->prf_task_id) {
    case TASK_ID_BASS: {

    } break;
    case TASK_ID_BASC: {

    } break;
    default:
        break;
    }
}

static void gapm_activity_created_ind(ke_msg_id_t const msgid,
                                      void const *param,
                                      ke_task_id_t const dest_id,
                                      ke_task_id_t const src_id)
{
    struct gapm_activity_created_ind *p_param =
        (struct gapm_activity_created_ind *)param;
    LOGI(" gapm_activity_created_ind  actv_idx = %d,actv_type = %d \r\n",
         p_param->actv_idx, p_param->actv_type);
    switch (p_param->actv_type) {
    case GAPM_ACTV_TYPE_ADV: {
        app_env.adv_actv_idx = p_param->actv_idx;
        app_set_adv_data();
    } break;
    default:
        break;
    }
}

static void gapm_activity_stop_ind(ke_msg_id_t const msgid, void const *param,
                                   ke_task_id_t const dest_id,
                                   ke_task_id_t const src_id)
{
    struct gapm_activity_stopped_ind *p_param =
        (struct gapm_activity_stopped_ind *)param;
    LOGI(" actv_id=%d   actv_type=%d, reason=0x%x\r\n", p_param->actv_idx,
         p_param->actv_type, p_param->reason);
    if (p_param->actv_idx == app_env.adv_actv_idx) {
        app_env.adv_state = APP_ADV_STATE_STOPPED;
    }
}

static uint8_t gapm_callback(ke_msg_id_t const msgid, void const *param,
                             ke_task_id_t const dest_id,
                             ke_task_id_t const src_id)
{
    switch (msgid) {
    case GAPM_CMP_EVT:
        gapm_cmp_evt(msgid, param, dest_id, src_id);
        break;
    case GAPM_DEV_BDADDR_IND:
        LOGI("GAPM_DEV_BDADDR_IND\r\n");
        break;
    case GAPM_GEN_RAND_NB_IND: {
        struct gapm_gen_rand_nb_ind *p_param =
            (struct gapm_gen_rand_nb_ind *)param;
        // First part of IRK
        if (app_env.rand_cnt == 1) {
            memcpy(&app_env.loc_irk[0], &p_param->randnb.nb[0], 8);
        }
        // Second part of IRK
        else if (app_env.rand_cnt == 2) {
            memcpy(&app_env.loc_irk[8], &p_param->randnb.nb[0], 8);
        }
    } break;
    case GAPM_ACTIVITY_CREATED_IND: {
        gapm_activity_created_ind(msgid, param, dest_id, src_id);
    } break;
    case GAPM_ACTIVITY_STOPPED_IND: {
        gapm_activity_stop_ind(msgid, param, dest_id, src_id);
    } break;
    case GAPM_SCAN_REQUEST_IND:
        LOGI("GAPM_SCAN_REQUEST_IND\r\n");
        break;
    case GAPM_PROFILE_ADDED_IND: {
        gapm_profile_add_ind(msgid, param, dest_id, src_id);
    }
        break;
        case GAPM_EXT_ADV_REPORT_IND:
        {
			struct gapm_ext_adv_report_ind *p_param =
                (struct gapm_ext_adv_report_ind *)param;
#if (SCAN_RSSI_DEBUG)
			LOGI("rssi=%d\n", p_param->rssi);
#endif
#if 1
			LOGI("scan len=%d mac addr:\n", p_param->length); // scan
			for(int i = 0; i < 6; i++)
			{
				LOGI("%02x ", p_param->trans_addr.addr[i]);
			}
			LOGI("\n");
#endif
        }
    default:
        break;
    }
    return (KE_MSG_CONSUMED);
}

static uint8_t gapc_callback(ke_msg_id_t const msgid, void const *param,
                             ke_task_id_t const dest_id,
                             ke_task_id_t const src_id)
{
    uint8_t conidx = KE_IDX_GET(src_id);
    switch (msgid) {
    case GAPC_CMP_EVT: {
        struct gapc_cmp_evt const *p_param = (struct gapc_cmp_evt const *)param;
        LOGI("GAPC_CMP_EVT   operation = 0x%x, status = 0x%x   conidx = "
             "0x%x\r\n",
             p_param->operation, p_param->status, conidx);
    } break;
    case GAPC_CONNECTION_REQ_IND: {

        struct gapc_connection_req_ind *p_param =
            (struct gapc_connection_req_ind *)param;
        LOGI(" GAPC_CONNECTION_REQ_IND conhdl = x%x,  conidx = 0x%x ",
             p_param->conhdl, conidx);
        LOGI("conn_intv:%d, role=%d   addr: ", p_param->con_interval,
             p_param->role);
        //        DUMP_DATA_PRINTF(&(p_param->peer_addr.addr[0]),
        //        GAP_BD_ADDR_LEN);
        // device as slave
        if (p_param->role == GAPM_ROLE_SLAVE) {
            app_env.slave_conidx    = conidx;
            app_env.slave_connected = true;
        }
        // Check if the received connection index is valid
        if (conidx != GAP_INVALID_CONIDX) {
            struct gapc_connection_cfm cfm = {0};
            cfm.pairing_lvl                = GAP_PAIRING_UNAUTH;
            xc_ble_conn_cfm(conidx, &cfm);
            xc_ble_gatt_cli_mtu_exch(conidx, app_env.user_lid);
        }
        //		#if (BLE_SEC_CON)
        //		xc_ble_req_security(conidx, GAP_AUTH_REQ_SEC_CON_BOND);
        //		#else // (BLE_SEC_CON)
        //		xc_ble_req_security(conidx, GAP_AUTH_REQ_NO_MITM_BOND);
        //		#endif // (BLE_SEC_CON)

        // xc_ble_set_pkt_size(conidx, 251, 2120);

    } break;
    case GAPC_DISCONNECT_IND: {
        struct gapc_disconnect_ind *p_param =
            (struct gapc_disconnect_ind *)param;
        LOGI("GAPC_DISCONNECT_IND  conidx = 0x%x, reason = 0x%x\r\n", conidx,
             p_param->reason);
        if (conidx == app_env.slave_conidx) {
            app_env.slave_conidx    = INVALID_DATA;
            app_env.slave_connected = false;
            app_start_advertising();
        }
        custom_svc_tx_char_notify = DISABLE;
    } break;
    case GAPC_GET_DEV_INFO_REQ_IND: {
        gapc_get_device_info_req_ind(msgid, param, dest_id, src_id);
    } break;
    case GAPC_SET_DEV_INFO_REQ_IND: {
        struct gapc_set_dev_info_req_ind *p_param =
            (struct gapc_set_dev_info_req_ind *)param;
        struct gapc_set_dev_info_cfm cfm = {0};
        LOGI("GAPC_SET_DEV_INFO_REQ_IND  param->req=0x%x,conidx=0x%x\r\n",
             p_param->req, conidx);
        xc_ble_set_dev_info_cfm(conidx, &cfm);
    } break;
    case GAPC_PARAM_UPDATE_REQ_IND: {
        struct gapc_param_update_req_ind *p_param =
            (struct gapc_param_update_req_ind *)param;
        struct gapc_param_update_cfm cfm = {0};
        LOGI("GAPC_PARAM_UPDATE_REQ_IND  "
             "conidx=0x%x,intv_max=0x%x,intv_min=0x%x",
             conidx, p_param->intv_max, p_param->intv_min);
        LOGI("latency=0x%x,time_out=0x%x\r\n", p_param->latency,
             p_param->time_out);
        // Check if the received Connection Handle was valid
        if (app_env.conidx != GAP_INVALID_CONIDX) {
            cfm.accept     = true;
            cfm.ce_len_min = CE_LEN_MIN;
            cfm.ce_len_max = CE_LEN_MAX;
            xc_ble_param_update_cfm(conidx, &cfm);
        }
    } break;
    case GAPC_PARAM_UPDATED_IND: {
        struct gapc_param_updated_ind *p_param =
            (struct gapc_param_updated_ind *)param;
        LOGI("GAPC_PARAM_UPDATED_IND "
             "conidx=0x%x,con_interval=0x%x,con_latency=0x%x ",
             conidx, p_param->con_interval, p_param->con_latency);
        LOGI("sup_to=0x%x\r\n", p_param->sup_to);
    } break;
    case GAPC_LE_PKT_SIZE_IND: {
        struct gapc_le_pkt_size_ind *p_param =
            (struct gapc_le_pkt_size_ind *)param;
        LOGI("GAPC_LE_PKT_SIZE_IND "
             "conidx=0x%x, max_rx_octets:%d",
             conidx, p_param->max_rx_octets);
        LOGI("max_rx_time:%d,max_tx_octets:%d, "
             "max_tx_time :%d\r\n",
             p_param->max_rx_time, p_param->max_tx_octets,
             p_param->max_tx_time);
    } break;
    case GAPC_CON_RSSI_IND: {
        struct gapc_con_rssi_ind *p_param = (struct gapc_con_rssi_ind *)param;
        LOGI("GAPC_CON_RSSI_IND conidx=0x%x,rssi = %d\r\n", conidx,
             p_param->rssi);
    } break;
    case GAPC_LE_PHY_IND: {
        struct gapc_le_phy_ind *p_param = (struct gapc_le_phy_ind *)param;
        LOGI("GAPC_LE_PHY_IND conidx=0x%x  tx phy:%d  rx phy:%d \r\n", conidx,
             p_param->tx_phy, p_param->rx_phy);
    } break;
    case GAPC_BOND_REQ_IND:
        // gapc_bond_req_ind_handler(msgid, p_param, dest_id,src_id)
        break;
    case GAPC_BOND_IND:
        // gapc_bond_ind_handler(msgid, p_param, dest_id,src_id)
        break;
    case GAPC_SECURITY_IND:
        // gapc_security_ind_handler(msgid, p_param, dest_id,src_id)
        break;
    case GAPC_ENCRYPT_REQ_IND:
        // gapc_encrypt_req_ind_handler(msgid, p_param, dest_id,src_id)
        break;
    case GAPC_ENCRYPT_IND:
        // gapc_encrypt_ind_handler(msgid, p_param, dest_id,src_id)
        break;
    default:
        break;
    }
    return (KE_MSG_CONSUMED);
}
#if (SLAVE_SEND_TEST_DATA)

static int slave_send_data_timer_handler(ke_msg_id_t const msgid, void *p_param,
                           ke_task_id_t const dest_id,
                           ke_task_id_t const src_id)
{
    ke_timer_set(SLAVE_SEND_TEST_DATA_TIMER, TASK_APP, 1000);
    LOGI("send idx");
    if(custom_svc_tx_char_notify == ENABLE){
        LOGI("send_data\n");
        uint8_t data[]            = {0x12, 0x13, 0x14};
        slave_send_data(data, sizeof(data), CUSTOM_SVC_TX_CHAR_VAL);
    }
    return (KE_MSG_CONSUMED);
}
#endif // (SLAVE_SEND_TEST_DATA)
/* Default State handlers definition. */
KE_MSG_HANDLER_TAB(app){
#if(SLAVE_SEND_TEST_DATA)
    {SLAVE_SEND_TEST_DATA_TIMER, (ke_msg_func_t)slave_send_data_timer_handler},
#endif //(SLAVE_SEND_TEST_DATA)
    {KE_MSG_DEFAULT_HANDLER, (ke_msg_func_t)app_msg_handler},
};

/* Defines the place holder for the states of all the task instances. */
ke_state_t app_state[APP_IDX_MAX];

// Application task descriptor
const struct ke_task_desc TASK_DESC_APP = {app_msg_handler_tab, app_state,
                                           APP_IDX_MAX,
                                           ARRAY_LEN(app_msg_handler_tab)};
#endif // (BLE_APP_PRESENT)
/// @} APPTASK
