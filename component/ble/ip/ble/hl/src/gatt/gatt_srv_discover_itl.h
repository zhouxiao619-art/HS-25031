#ifndef GATT_SRV_DISCOVER_ITL_H_
#define GATT_SRV_DISCOVER_ITL_H_

/// Server discover procedure structure.
typedef struct gatt_srv_discover_proc
{
    /// Procedure header - required for any Attribute procedure
    gatt_proc_handler_t     hdr;
    /// Pointer to the searched value
    co_buf_t*               p_val_buf;
    /// Pointer to the buffer used for response
    co_buf_t*               p_rsp_buf;
    /// Search start handle
    uint16_t                start_hdl;
    /// Seatch end handle
    uint16_t                end_hdl;
    /// Found handle
    uint16_t                hdl;
    /// Found End Group handle
    uint16_t                end_grp_hdl;
    /// Maximum size for the response
    uint16_t                max_rsp_len;
    /// ATT Operation code received
    uint8_t                 pdu_code;
    /// Searched UUID Type (@enum gatt_uuid_type)
    uint8_t                 uuid_type;
    /// Searched UUID
    uint8_t                 uuid[GATT_UUID_128_LEN];
} gatt_srv_discover_proc_t;

typedef struct
{
    uint16_t (*gatt_srv_discover_l2cap_att_find_req_handler)(uint8_t conidx, gatt_srv_discover_proc_t* p_proc,
                                                               l2cap_att_find_info_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
    uint16_t (*gatt_srv_discover_rsp_val_prepare)(gatt_srv_discover_proc_t* p_proc, uint16_t hdl, uint16_t end_grp_hdl,
                                                    gatt_db_svc_t* p_svc, gatt_db_att_t* p_att,
                                                    uint8_t* p_out, uint16_t* p_length);
    void (*gatt_srv_discover_proc_continue)(uint8_t conidx, gatt_srv_discover_proc_t* p_proc, uint8_t proc_state,
                                           uint16_t status);
} indir_gatt_srv_discover_itl_api_tbl_t;
extern indir_gatt_srv_discover_itl_api_tbl_t gatt_srv_discover_itl_api_tbl;

#define gatt_srv_discover_l2cap_att_find_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_discover_itl_api_tbl.gatt_srv_discover_l2cap_att_find_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#define gatt_srv_discover_rsp_val_prepare(p_proc, hdl, end_grp_hdl, p_svc, p_att, p_out, p_length) gatt_srv_discover_itl_api_tbl.gatt_srv_discover_rsp_val_prepare(p_proc, hdl, end_grp_hdl, p_svc, p_att, p_out, p_length)
#define gatt_srv_discover_proc_continue(conidx, p_proc, proc_state, status) gatt_srv_discover_itl_api_tbl.gatt_srv_discover_proc_continue(conidx, p_proc, proc_state, status)

#endif
