/**
 ****************************************************************************************
 *
 * @file app_sec.c
 *
 * @brief Application Security Entry Point
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"
#if (BLE_APP_PRESENT)
#if (BLE_HOST_SUPPORT_SMP)
#include "rwip_config.h"

#include <string.h>
#include "co_utils.h"
#include "co_math.h"
//#include "gapc_task.h"      // GAP Controller Task API Definition
#include "gap.h"            // GAP Definition
#include "gapc.h"           // GAPC Definition
#include "gapc_int.h"
#include "prf_types.h"

#include "app_sec.h"        // Application Security API Definition
#include "app_task.h"       // Application Manager API Definition

#if (NVDS_SUPPORT)
#include "nvds.h"           // NVDS API Definitions
#endif //(NVDS_SUPPORT)

#include "app_task.h"
uint8_t bond_flag = 0;
struct gapc_ltk g_ltk = {0};
/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// Application Security Environment Structure
struct app_sec_env_tag app_sec_env;

/*
 * GLOBAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

void app_sec_init()
{
    /*------------------------------------------------------
     * RETRIEVE BOND STATUS
     *------------------------------------------------------*/
    #if (NVDS_SUPPORT)
    uint8_t length = NVDS_LEN_PERIPH_BONDED;

    // Get bond status from NVDS
    if (nvds_get(NVDS_TAG_PERIPH_BONDED, &length, (uint8_t *)&app_sec_env.bonded) != NVDS_OK)
    {
        // If read value is invalid, set status to not bonded
        app_sec_env.bonded = false;
    }

    if ((app_sec_env.bonded != true) && (app_sec_env.bonded != false))
    {
        app_sec_env.bonded = false;
    }
    LOGI("===bond_state:%d\r\n",app_sec_env.bonded);
   #endif //(NVDS_SUPPORT)
}

bool app_sec_get_bond_status(void)
{
    return app_sec_env.bonded;
}

#if (NVDS_SUPPORT)
void app_sec_remove_bond(void)
{
    #if (BLE_APP_HID)
    uint16_t ntf_cfg = PRF_CLI_STOP_NTFIND;
    #endif //(BLE_APP_HID)

    // Check if we are well bonded
    if (app_sec_env.bonded == true)
    {
        // Update the environment variable
        app_sec_env.bonded = false;

        if (nvds_put(NVDS_TAG_PERIPH_BONDED, NVDS_LEN_PERIPH_BONDED,
                     (uint8_t *)&app_sec_env.bonded) != NVDS_OK)
        {
            ASSERT_ERR(0);
        }

        if (nvds_del(NVDS_TAG_LTK) != NVDS_OK)
        {
            ASSERT_ERR(0);
        }

        if (nvds_del(NVDS_TAG_PEER_BD_ADDRESS) != NVDS_OK)
        {
            ASSERT_ERR(0);
        }
     
        #if (BLE_APP_HID)
        if (nvds_put(NVDS_TAG_MOUSE_NTF_CFG, NVDS_LEN_MOUSE_NTF_CFG,
                     (uint8_t *)&ntf_cfg) != NVDS_OK)
        {
            ASSERT_ERR(0);
        }
        #endif //(BLE_APP_HID)
    }
}
#endif //(NVDS_SUPPORT)


/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */
static int app_sec_msg_dflt_handler(ke_msg_id_t const msgid,
                                    void *param,
                                    ke_task_id_t const dest_id,
                                    ke_task_id_t const src_id)
{
    // Drop the message

    return (KE_MSG_CONSUMED);
}





static int gapc_bond_req_ind_handler(ke_msg_id_t const msgid,
                                     void const * p_param,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{
    struct gapc_bond_req_ind *param = (struct gapc_bond_req_ind *)p_param;
    LOGI(" [debug] gapc_bond_req_ind_handler,request:0x%x \r\n",param->request);
    // Prepare the GAPC_BOND_CFM message
    struct gapc_bond_cfm *cfm = KE_MSG_ALLOC(GAPC_BOND_CFM,
                                             src_id, TASK_APP,
                                             gapc_bond_cfm);                                          
    switch (param->request)
    {
        case (GAPC_PAIRING_REQ):
        {
            cfm->request = GAPC_PAIRING_RSP;
            {
                cfm->accept  = true;
				#if (BLE_SEC_CON)
				cfm->data.pairing_feat.auth      = GAP_AUTH_REQ_SEC_CON_BOND;
				#else // (BLE_SEC_CON)
				cfm->data.pairing_feat.auth      = GAP_AUTH_REQ_NO_MITM_BOND;
				#endif // (BLE_SEC_CON)
                
                app_env.sec_con_enabled = true;
                cfm->data.pairing_feat.iocap     = GAP_IO_CAP_NO_INPUT_NO_OUTPUT;//GAP_IO_CAP_KB_ONLY;//GAP_IO_CAP_DISPLAY_ONLY;//GAP_IO_CAP_NO_INPUT_NO_OUTPUT;
                cfm->data.pairing_feat.key_size  = 16;
                cfm->data.pairing_feat.oob       = GAP_OOB_AUTH_DATA_NOT_PRESENT;
                cfm->data.pairing_feat.sec_req   = GAP_SEC1_NOAUTH_PAIR_ENC;//GAP_SEC1_AUTH_PAIR_ENC;//GAP_NO_SEC;
                cfm->data.pairing_feat.rkey_dist = GAP_KDIST_ENCKEY | GAP_KDIST_IDKEY;
                cfm->data.pairing_feat.ikey_dist = GAP_KDIST_ENCKEY | GAP_KDIST_IDKEY;
            }
        } break;

        case (GAPC_LTK_EXCH):
        {
            // Counter
            uint8_t counter;
            cfm->accept  = true;
            cfm->request = GAPC_LTK_EXCH;
            // Generate all the values
            cfm->data.ltk.ediv = (uint16_t)co_rand_word();

            for (counter = 0; counter < RAND_NB_LEN; counter++)
            {
                cfm->data.ltk.ltk.key[counter]    = (uint8_t)co_rand_word();
                cfm->data.ltk.randnb.nb[counter] = (uint8_t)co_rand_word();
            }

            for (counter = RAND_NB_LEN; counter < KEY_LEN; counter++)
            {
                cfm->data.ltk.ltk.key[counter]    = (uint8_t)co_rand_word();
            }
#if (1)
            LOGI( "nvds_put cfm->ediv=0x%x\r\nparam_randnb:",cfm->data.ltk.ediv);
            for(uint8_t i=0;i<GAP_RAND_NB_LEN;i++)
                LOGI( "%x",cfm->data.ltk.randnb.nb[i]);  
            LOGI("\r\nltk:");
            for(uint8_t i=0;i<GAP_KEY_LEN;i++)
                LOGI( "%x",cfm->data.ltk.ltk.key[i]);  
            LOGI("\r\n");
#endif             

            #if (NVDS_SUPPORT)
            uint8_t err = nvds_del(NVDS_TAG_LTK);
           LOGI("err2 =%d \n", err);
            // Store the generated value in NVDS
            if (nvds_put(NVDS_TAG_LTK, NVDS_LEN_LTK, (uint8_t *)&cfm->data.ltk) != NVDS_OK)
            {
                ASSERT_ERR(0);
            }
            
//            uint8_t buff5[10] = {1,2,3,4,5,6,9,8,9,11};
//          // LOGI("nvds del:%d \r\n",nvds_del(16)); 
//           if (nvds_put(18, 10, buff5) != NVDS_OK)               
//           {
//               LOGI("77111\r\n");
//               ASSERT_ERR(0);
//           }
//           LOGI("77222\r\n");
  
            #endif // #if (NVDS_SUPPORT)
        } break;


        case (GAPC_IRK_EXCH):
        {
            #if (NVDS_SUPPORT)
            uint8_t addr_len = BD_ADDR_LEN;
            #endif //(NVDS_SUPPORT)

            cfm->accept  = true;
            cfm->request = GAPC_IRK_EXCH;

            // Load IRK
            memcpy(cfm->data.irk.irk.key, app_env.loc_irk, KEY_LEN);

            #if (NVDS_SUPPORT)
            if (nvds_get(NVDS_TAG_BD_ADDRESS, &addr_len, cfm->data.irk.addr.addr) != NVDS_OK)
            #endif //(NVDS_SUPPORT)
            {
                ASSERT_ERR(0);
            }
            // load device address
            cfm->data.irk.addr.addr_type = (cfm->data.irk.addr.addr[5] & 0xC0) ? ADDR_RAND : ADDR_PUBLIC;
        } break;


        //#if (BLE_APP_HT)
        case (GAPC_TK_EXCH):
        {
            // Generate a PIN Code- (Between 100000 and 999999)
            uint32_t pin_code = (100000 + (co_rand_word()%900000));

            LOGI("app_sec GAPC_TK_EXCH: tk_type=%d\r\n",param->data.tk_type);
            cfm->accept  = true;
            cfm->request = GAPC_TK_EXCH;

            // Set the TK value
            memset(cfm->data.tk.key, 0, KEY_LEN);

            cfm->data.tk.key[0] = (uint8_t)((pin_code & 0x000000FF) >>  0);
            cfm->data.tk.key[1] = (uint8_t)((pin_code & 0x0000FF00) >>  8);
            cfm->data.tk.key[2] = (uint8_t)((pin_code & 0x00FF0000) >> 16);
            cfm->data.tk.key[3] = (uint8_t)((pin_code & 0xFF000000) >> 24);

           LOGI("###GAPC_TK_EXCH pincode=%d\r\n", pin_code);

        } break;
        //#endif //(BLE_APP_HT)

        default:
        {
            ASSERT_ERR(0);
        } break;
    }

    // Send the message
    ke_msg_send(cfm);

    return (KE_MSG_CONSUMED);
}

static int gapc_bond_ind_handler(ke_msg_id_t const msgid,
                                 void const *p_param,
                                 ke_task_id_t const dest_id,
                                 ke_task_id_t const src_id)
{
    struct gapc_bond_ind const *param = (struct gapc_bond_ind const *)p_param;

    LOGI(" [debug] gapc_bond_ind_handler : info=%d\r\n", param->info);
    switch (param->info)
    {
        case (GAPC_PAIRING_SUCCEED):
        {
            // Update the bonding status in the environment
            app_sec_env.bonded = true;
            bond_flag = 1;
            LOGI("GAPC_PAIRING_SUCCEED auth=%d,ltk_present=%d\r\n", 
                                param->data.pairing.level,param->data.pairing.ltk_present);

            // Update the bonding status in the environment
            #if (PLF_NVDS)
             uint8_t err = nvds_del(NVDS_TAG_PERIPH_BONDED);
           LOGI("err1 =%d \n", err);
            if (nvds_put(NVDS_TAG_PERIPH_BONDED, NVDS_LEN_PERIPH_BONDED,
                         (uint8_t *)&app_sec_env.bonded) != NVDS_OK)
            {
                // An error has occurred during access to the NVDS
                ASSERT_ERR(0);
                 LOGI("3\n");
            }
             LOGI("4\n");
            // Set the BD Address of the peer device in NVDS
            uint8_t err2 = nvds_del(NVDS_TAG_PEER_BD_ADDRESS);
           LOGI("err2 =%d \n", err);
			struct app_env_tag *app_env = get_app_env();
            if (nvds_put(NVDS_TAG_PEER_BD_ADDRESS, NVDS_LEN_PEER_BD_ADDRESS,
                         (uint8_t *)gapc_get_bdaddr(app_env->slave_conidx, GAPC_SMP_INFO_PEER)) != NVDS_OK)
            {
                // An error has occurred during access to the NVDS
                ASSERT_ERR(0);
                  LOGI("5\n");
            }
          LOGI("6\n");
            #endif //(PLF_NVDS)



        } break;

        case (GAPC_REPEATED_ATTEMPT):
        {
           // app_disconnect();
        } break;

        case (GAPC_IRK_EXCH):
        {
           
            #if (NVDS_SUPPORT)
           // Store peer identity in NVDS
          LOGI("GAPC_IRK_EXCH\r\n");
            uint8_t err = nvds_del(NVDS_TAG_PEER_IRK);
           LOGI("err2 =%d \n", err);
           if (nvds_put(NVDS_TAG_PEER_IRK, NVDS_LEN_PEER_IRK, (uint8_t *)&param->data.irk.irk.key[0]) != NVDS_OK) 
          
           {
              LOGI("1\r\n");
               ASSERT_ERR(0);
           }
            LOGI("2\r\n");

           #endif // (NVDS_SUPPORT)
        } break;

        case (GAPC_PAIRING_FAILED):
        {
           // app_sec_send_security_req(0);
        } break;

        // In Secure Connections we get BOND_IND with SMPC calculated LTK
        case (GAPC_LTK_EXCH) :
        {
    LOGI( "GAPC_LTK_EXCH sec_con_enabled=%d\r\n",app_env.sec_con_enabled);

            LOGI( " param->ediv=0x%x\r\nparam_randnb:",param->data.ltk.ediv);
            for(uint8_t i=0;i<GAP_RAND_NB_LEN;i++)
                LOGI( "%x",param->data.ltk.randnb.nb[i]);  
            LOGI("\r\nltk:");
            for(uint8_t i=0;i<GAP_KEY_LEN;i++)
                LOGI( "%x",param->data.ltk.ltk.key[i]);  
            LOGI("\r\n");

            #if (0)
            if (app_env.sec_con_enabled == true)
            {
                #if (NVDS_SUPPORT)
                // Store LTK in NVDS
                if (nvds_put(NVDS_TAG_LTK, NVDS_LEN_LTK,(uint8_t *)&param->data.ltk.ltk.key[0]) != NVDS_OK)
                {
                    ASSERT_ERR(0);
                }
                #endif // (NVDS_SUPPORT)
            }
            #endif // (BLE_APP_SEC_CON)
        }
        break;

        default:
        {
            ASSERT_ERR(0);
        } break;
    }

    return (KE_MSG_CONSUMED);
}

static int gapc_encrypt_req_ind_handler(ke_msg_id_t const msgid,
                                        void const *p_param,
                                        ke_task_id_t const dest_id,
                                        ke_task_id_t const src_id)
{
    #if (NVDS_SUPPORT)
    struct gapc_encrypt_req_ind const *param = (struct gapc_encrypt_req_ind const *)p_param;
    #endif // (NVDS_SUPPORT)
    LOGI(" [debug] gapc_encrypt_req_ind_handler \r\n");

    #if (NVDS_SUPPORT)
    // LTK value
    struct gapc_ltk ltk;
    // Length
    uint8_t length = NVDS_LEN_LTK;
    #endif // #if (NVDS_SUPPORT)

    // Prepare the GAPC_ENCRYPT_CFM message
    struct gapc_encrypt_cfm *cfm = KE_MSG_ALLOC(GAPC_ENCRYPT_CFM,
                                                src_id, TASK_APP,
                                                gapc_encrypt_cfm);

    cfm->found    = false;
    

    LOGI("app_sec gapc_encrypt_req_ind_handler: bonded=%d\r\n", app_sec_env.bonded);


   // if (app_sec_env.bonded)
    {
        #if (NVDS_SUPPORT)
        // Retrieve the required informations from NVDS
        if (nvds_get(NVDS_TAG_LTK, &length, (uint8_t *)&ltk) == NVDS_OK)
        {
       

            LOGI( "nvds_get param->ediv=0x%x,ltk.ediv=0x%x\r\nparam_randnb:",param->ediv,ltk.ediv);
            for(uint8_t i=0;i<GAP_RAND_NB_LEN;i++)
                LOGI( "%x",param->rand_nb.nb[i]);  
            LOGI("\r\nltk.randnb.nb:");
            for(uint8_t i=0;i<GAP_RAND_NB_LEN;i++)
                LOGI( "%x",ltk.randnb.nb[i]);  
            LOGI("\r\n");
            
        
            // Check if the provided EDIV and Rand Nb values match with the stored values
            if ((param->ediv == ltk.ediv) &&
                !memcmp(&param->rand_nb.nb[0], &ltk.randnb.nb[0], sizeof(struct rand_nb)))
            {
                LOGI("EDIV and randnb are same!!!\r\n");
                cfm->found    = true;
                cfm->key_size = 16;
                memcpy(&cfm->ltk, &ltk.ltk, sizeof(struct gap_sec_key));
                bond_flag = 1;
            }
            else
            {
                LOGI("EDIV and randnb not same!!!\r\n");
            }
            /*
             * else we are bonded with another device, disconnect the link
             */
        }
        else
        {
            ASSERT_ERR(0);
        }
        #endif // (NVDS_SUPPORT)
    }
    /*
     * else the peer device is not known, an error should trigger a new pairing procedure.
     */

    // Send the message
    ke_msg_send(cfm);

    
    
    

    return (KE_MSG_CONSUMED);
}


static int gapc_encrypt_ind_handler(ke_msg_id_t const msgid,
                                    void const *p_param,
                                    ke_task_id_t const dest_id,
                                    ke_task_id_t const src_id)
{
    struct gapc_encrypt_ind const *param = (struct gapc_encrypt_ind const *)p_param;
    LOGI(" [debug] gapc_encrypt_ind_handler \r\n");

    // encryption/ re-encryption succeeded

    LOGI("app_sec gapc_encrypt_ind_handler: auth=%d\r\n", param->pairing_lvl);


//    struct gapc_set_le_pkt_size_cmd *req = KE_MSG_ALLOC(GAPC_SET_LE_PKT_SIZE_CMD,
//                                                        KE_BUILD_ID(TASK_GAPC, KE_IDX_GET(src_id)), TASK_APP,
//                                                        gapc_set_le_pkt_size_cmd);

//    req->operation = GAPC_SET_LE_PKT_SIZE;
//    req->tx_octets = 0xFB;
//    req->tx_time = 2120;

//    // Send the message
//    ke_msg_send(req);


    
    
    return (KE_MSG_CONSUMED);
}





 /*
  * LOCAL VARIABLE DEFINITIONS
  ****************************************************************************************
  */

/// Default State handlers definition
const struct ke_msg_handler app_sec_msg_handler_list[] =
{
    // Note: first message is latest message checked by kernel so default is put on top.
    {KE_MSG_DEFAULT_HANDLER,  (ke_msg_func_t)app_sec_msg_dflt_handler},

    {GAPC_BOND_REQ_IND,       (ke_msg_func_t)gapc_bond_req_ind_handler},
    {GAPC_BOND_IND,           (ke_msg_func_t)gapc_bond_ind_handler},

    {GAPC_ENCRYPT_REQ_IND,    (ke_msg_func_t)gapc_encrypt_req_ind_handler},
    {GAPC_ENCRYPT_IND,        (ke_msg_func_t)gapc_encrypt_ind_handler},
};

const struct app_subtask_handlers app_sec_handlers = {&app_sec_msg_handler_list[0], ARRAY_LEN(app_sec_msg_handler_list)};
#endif
#endif // (BLE_APP_PRESENT)

/// @} APP
