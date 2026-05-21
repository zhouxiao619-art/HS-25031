#ifndef L2CAP_SIG_ITL_H_
#define L2CAP_SIG_ITL_H_

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if BLE_HOST_PRESENT
#if (BLE_L2CAP)
#if (BLE_LECB)

typedef void (*l2cap_sig_handler_func_t)(uint8_t conidx, uint8_t pkt_id, l2cap_sig_pdu_t* p_pdu, co_buf_t* p_buf);

typedef struct
{
    l2cap_sig_handler_func_t (*l2cap_sig_get_handler)(uint8_t opcode);
} indir_l2cap_sig_itl_api_tbl_t;
extern indir_l2cap_sig_itl_api_tbl_t l2cap_sig_itl_api_tbl;

#define l2cap_sig_get_handler(opcode) l2cap_sig_itl_api_tbl.l2cap_sig_get_handler(opcode)

#endif  // (BLE_LECB)
#endif // (BLE_L2CAP)
#endif // (BLE_HOST_PRESENT)

#endif // L2CAP_SIG_ITL_H_
