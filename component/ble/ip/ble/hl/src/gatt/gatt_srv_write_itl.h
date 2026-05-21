#ifndef GATT_SRV_WRITE_ITL_H_
#define GATT_SRV_WRITE_ITL_H_

/// Bit field used to retrieve a procedure during AES-CMAC operation
enum gatt_srv_write_info_bf
{
    /// Connection Index
    GATT_SRV_WRITE_CONIDX_MASK      = 0x000000FF,
    GATT_SRV_WRITE_CONIDX_LSB       = 0,
    /// Procedure token
    GATT_SRV_WRITE_TOKEN_MASK       = 0x00FFFF00,
    GATT_SRV_WRITE_TOKEN_LSB        = 8,
};
/// Server write procedure structure.
typedef struct gatt_srv_write_proc
{
    /// Procedure header - required for any Attribute procedure
    gatt_proc_handler_t     hdr;
    /// Pointer to current buffer
    co_buf_t*               p_buf;
    /// Pointer to buffer in prepare queue list where new buffer should be inserted after
    co_buf_t*               p_prev_prep_buf;
    /// Attribute handle targeted.
    uint16_t                hdl;
    /// offset of the attribute value
    uint16_t                offset;
    /// Current Attribute value length
    uint16_t                att_val_len;
    /// Current Attribute maximum value length
    uint16_t                att_max_len;
    /// Write access type
    uint8_t                 access;
    /// Local Service User identifier
    uint8_t                 svc_user_lid;
    /// On prepare write, push data of same handle in same buffer
    bool                    append_data;
    /// Used to know if write a value with offset is authorized or not
    bool                    write_with_offset_authz;
} gatt_srv_write_proc_t;


/// Server execute write procedure structure.
typedef struct gatt_srv_write_exe_proc
{
    /// Procedure header - required for any Attribute procedure
    gatt_proc_handler_t     hdr;
    /// write execution request flag
    uint8_t                 exe_flag;
    /// Attribute handle targeted.
    uint16_t                hdl;
} gatt_srv_write_exe_proc_t;


/// Buffer meta-data value for prepare write
typedef struct gatt_srv_write_prep_meta
{
    /// Attribute handle
    uint16_t               hdl;
    /// Value offset
    uint16_t               offset;
    /// Current Attribute value length
    uint16_t               att_val_len;
    /// Current Attribute maximum value length
    uint16_t               att_max_len;
    /// Total value length
    uint16_t               total_len;
    /// User local identifier targeted
    uint8_t                svc_user_lid;
} gatt_srv_write_prep_meta_t;

typedef struct
{
    uint16_t (*gatt_srv_write_l2cap_att_wr_req_handler)(uint8_t conidx, gatt_srv_write_proc_t* p_proc,
                                                          l2cap_att_prep_wr_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
    uint16_t (*gatt_srv_write_l2cap_att_exe_wr_req_handler)(uint8_t conidx, gatt_srv_write_exe_proc_t* p_proc,
                                                              l2cap_att_exe_wr_req_t* p_pdu, co_buf_t* p_buf, uint16_t mtu);
#if (MIN_STACK)
    void (*gatt_cli_write_aes_cmac_cb)(uint8_t aes_status, const uint8_t* aes_res, uint32_t src_info);
#endif
    void (*gatt_srv_write_proc_continue)(uint8_t conidx, gatt_srv_write_proc_t* p_proc, uint8_t proc_state,
                                           uint16_t status);
    void (*gatt_srv_write_exe_proc_continue)(uint8_t conidx, gatt_srv_write_exe_proc_t* p_proc, uint8_t proc_state,
                                               uint16_t status);
} indir_gatt_srv_write_itl_api_tbl_t;
extern indir_gatt_srv_write_itl_api_tbl_t gatt_srv_write_itl_api_tbl;

#define gatt_srv_write_l2cap_att_wr_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_write_itl_api_tbl.gatt_srv_write_l2cap_att_wr_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#define gatt_srv_write_l2cap_att_exe_wr_req_handler(conidx, p_proc, p_pdu, p_buf, mtu) gatt_srv_write_itl_api_tbl.gatt_srv_write_l2cap_att_exe_wr_req_handler(conidx, p_proc, p_pdu, p_buf, mtu)
#if (MIN_STACK)
#define gatt_cli_write_aes_cmac_cb(aes_status, aes_res, src_info) gatt_srv_write_itl_api_tbl.gatt_cli_write_aes_cmac_cb(aes_status, aes_res, src_info)
#endif
#define gatt_srv_write_proc_continue(conidx, p_proc, proc_state, status) gatt_srv_write_itl_api_tbl.gatt_srv_write_proc_continue(conidx, p_proc, proc_state, status)
#define gatt_srv_write_exe_proc_continue(conidx, p_proc, proc_state, status) gatt_srv_write_itl_api_tbl.gatt_srv_write_exe_proc_continue(conidx, p_proc, proc_state, status)

#endif
