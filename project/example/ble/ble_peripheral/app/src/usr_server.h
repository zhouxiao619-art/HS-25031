/**
 ****************************************************************************************
 *
 * @file usr_server.h
 *
 * @brief Custom Server  profile database definitions.
 *
 * Copyright (c) 2022 - 2025, XinChip
 * All rights reserved.
 *
 ****************************************************************************************
 */
#ifndef _USR_SERVER_H_
#define _USR_SERVER_H_

#include <stdbool.h>
#include "app_task.h"
#include "dbg.h"
#include "gatt.h"
#include "gatt_msg.h"
#include "rwble_hl_config.h"
#include "xc_gatt_server_api.h"

#define CUSTOM_SVC_UUID                   0xFFF0
#define CUSTOM_SVC_RX_CHAR_UUID           0xFFF3
#define CUSTOM_SVC_TX_CHAR_UUID           0xFFF4
#define CUSTOM_SVC_RX_CHAR_VAL_MAX_LENGTH 20
#define CUSTOM_SVC_TX_CHAR_VAL_MAX_LENGTH 20

enum cust_svc
{
    CUSTOM_SVC_DECL = 0,
    CUSTOM_SVC_RX_CHAR_DECL_CHAR,
    CUSTOM_SVC_RX_CHAR_VAL,
    CUSTOM_SVC_TX_CHAR_DECL_CHAR,
    CUSTOM_SVC_TX_CHAR_VAL,
    CUSTOM_SVC_TX_CHAR_CFG,
};
uint8_t custom_svc_add(void);
uint8_t slave_send_data(uint8_t *data, uint8_t len, uint8_t att_idx);
bool usr_server_link_ready(void);
#endif // _USR_SERVER_H_
