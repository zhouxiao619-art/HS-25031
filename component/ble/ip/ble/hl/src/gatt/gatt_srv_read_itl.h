#ifndef GATT_SRV_READ_ITL_H_
#define GATT_SRV_READ_ITL_H_

/// Server read procedure structure.
typedef struct gatt_srv_read_proc
{
    /// Procedure header - required for any Attribute procedure
    gatt_proc_handler_t     hdr;
    /// Pointer to received PDU buffer (used only for multiple read)
    co_buf_t*               p_pdu_buf;
    /// Queue of buffer that represents value to return (multiple read values)
    co_list_t               buf_queue;
    /// Attribute handle targeted.
    uint16_t                hdl;
    /// offset of the attribute value
    uint16_t                offset;
    /// Response PDU length
    uint16_t                rsp_len;
    /// Maximum response size that remains
    uint16_t                rsp_remain_len;
    /// received PDU code
    uint8_t                 pdu_code;
} gatt_srv_read_proc_t;

typedef struct
{
    uint16_t (*gatt_srv_read_l2cap_att_rd_req_handler)(uint8_t conidx, gatt_srv_read_proc_t* p_proc,
                                                         l2cap_att_rd_blob_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
    uint16_t (*gatt_srv_read_next_hdl_get)(gatt_srv_read_proc_t* p_proc);
    uint16_t (*gatt_srv_read_l2cap_att_rd_mult_req_handler)(uint8_t conidx, gatt_srv_read_proc_t* p_proc,
                                                              l2cap_att_rd_mult_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
    void (*gatt_srv_read_proc_continue)(uint8_t conidx, gatt_srv_read_proc_t* p_proc, uint8_t proc_state,
                                          uint16_t status);
} indir_gatt_srv_read_itl_api_tbl_t;
extern indir_gatt_srv_read_itl_api_tbl_t gatt_srv_read_itl_api_tbl;

#define gatt_srv_read_l2cap_att_rd_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_read_itl_api_tbl.gatt_srv_read_l2cap_att_rd_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#define gatt_srv_read_next_hdl_get(p_proc) gatt_srv_read_itl_api_tbl.gatt_srv_read_next_hdl_get(p_proc)
#define gatt_srv_read_l2cap_att_rd_mult_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_read_itl_api_tbl.gatt_srv_read_l2cap_att_rd_mult_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#define gatt_srv_read_proc_continue(conidx, p_proc, proc_state, status) gatt_srv_read_itl_api_tbl.gatt_srv_read_proc_continue(conidx, p_proc, proc_state, status)
#endif
