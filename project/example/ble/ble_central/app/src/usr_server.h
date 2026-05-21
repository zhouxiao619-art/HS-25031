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

#include "app_task.h"
#include "dbg.h"
#include "gatt.h"
#include "gatt_msg.h"
#include "rwble_hl_config.h"
#include "xc_gatt_server_api.h"

// #define CUSTOM_SVC_UUID
// {0x00,0x00,0xFF,0x10,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0x80,0x5F,0x9B,0x34,0xFA}
// #define CUSTOM_SVC_RX_CHAR_UUID
// 0x00,0x00,0xFF,0x11,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0x80,0x5F,0x9B,0x34,0xFB
// #define CUSTOM_SVC_TX_CHAR_UUID
// 0x00,0x00,0xFF,0x12,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0x80,0x5F,0x9B,0x34,0xFB

#define CUSTOM_SVC_UUID                                                        \
    {                                                                          \
        0xFA, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00,      \
            0x00, 0x10, 0xFF, 0x00, 0x00                                       \
    }
#define CUSTOM_SVC_TX_CHAR_UUID                                                \
    0xFB, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00,    \
        0x11, 0xFF, 0x00, 0x00
#define CUSTOM_SVC_RX_CHAR_UUID                                                \
    0xFB, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00,    \
        0x12, 0xFF, 0x00, 0x00

#define CUSTOM_SVC_RX_CHAR_VAL_MAX_LENGTH (512)
#define CUSTOM_SVC_TX_CHAR_VAL_MAX_LENGTH (512)

#ifndef DISABLE
#define DISABLE  0
#endif // DISABLE

#ifndef ENABLE
#define ENABLE   1
#endif // ENABLE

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
#endif // _USR_SERVER_H_
