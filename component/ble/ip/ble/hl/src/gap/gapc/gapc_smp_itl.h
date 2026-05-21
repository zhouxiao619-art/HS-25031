#ifndef GAPC_SMP_ITL_H_
#define GAPC_SMP_ITL_H_

typedef uint8_t (*gapc_smp_handler_func_t)(uint8_t conidx, l2cap_smp_pdu_t* p_pdu, co_buf_t* p_buf);


/// L2CAP PDU handler information for packing/unpacking and function handler
typedef struct gapc_smp_handler_info
{
    /// Message handler
    gapc_smp_handler_func_t    handler;
    /// Pack/Unpack format string
    const char*                 pack_format;
    /// Length of L2CAP PDU
    uint16_t                    length;
} gapc_smp_handler_info_t;

typedef struct
{
    gapc_smp_handler_func_t (*gapc_get_l2cap_smp_handler)(uint8_t opcode);
} indir_gapc_smp_itl_api_tbl_t;
extern indir_gapc_smp_itl_api_tbl_t gapc_smp_itl_api_tbl;

#define gapc_get_l2cap_smp_handler(opcode) gapc_smp_itl_api_tbl.gapc_get_l2cap_smp_handler(opcode)
#endif
