#ifndef GATT_SRV_MTU_EXCH_ITL_H_
#define GATT_SRV_MTU_EXCH_ITL_H_

/// Server Mtu Exchange procedure structure.
typedef struct gatt_srv_mtu_exch_proc
{
    /// Procedure header - required for any Attribute procedure
    gatt_proc_handler_t     hdr;
    /// Negotiated MTU
    uint16_t                mtu_nego;
    /// Use to know if MTU request has been accepted
    bool                    accept;
} gatt_srv_mtu_exch_proc_t;

typedef struct
{
    uint16_t (*gatt_srv_write_l2cap_att_mtu_req_handler)(uint8_t conidx, gatt_srv_mtu_exch_proc_t* p_proc,
                                                            l2cap_att_mtu_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
    void (*gatt_srv_mtu_exch_proc_continue)(uint8_t conidx, gatt_srv_mtu_exch_proc_t* p_proc, uint8_t proc_state,
                                              uint16_t status);
} indir_gatt_srv_mtu_exch_itl_api_tbl_t;
extern indir_gatt_srv_mtu_exch_itl_api_tbl_t gatt_srv_mtu_exch_itl_api_tbl;

#define gatt_srv_write_l2cap_att_mtu_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_mtu_exch_itl_api_tbl.gatt_srv_write_l2cap_att_mtu_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#define gatt_srv_mtu_exch_proc_continue(conidx, p_proc, proc_state, status) gatt_srv_mtu_exch_itl_api_tbl.gatt_srv_mtu_exch_proc_continue(conidx, p_proc, proc_state, status)

#endif
