/**
 ****************************************************************************************
 *
 * @file usr_client.h
 *
 * @brief Custom client
 *
 * Copyright (c) 2022 - 2025, XinChip
 * All rights reserved.
 *
 ****************************************************************************************
 */

#ifndef _USR_CLIENT_H_
#define _USE_CLIENT_H_

#include "app_task.h"
#include "dbg.h"
#include "gatt_msg.h"
#include "usr_server.h"
#include "xc_gatt_client_api.h"

#define THROUGHTPUT_SEND_DATA_LEN 20

uint8_t get_cli_user_ild(void);
uint8_t app_cli_register(void);
void usr_cli_feat_enable(uint8_t conidx);
#endif // _USE_CLIENT_H_
