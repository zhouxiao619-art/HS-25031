#if 0
/*@TRACE*/
enum basc_msg_id
{
    /// Start the Battery Service Client Role - at connection
    // BASC_ENABLE_REQ                 = MSG_ID(BASC, 0x00),
    ///Confirm that cfg connection has finished with discovery results, or that normal cnx started
    BASC_ENABLE_RSP                 = MSG_ID(BASC, 0x01),

    /// Read Characteristic Value Request
    // BASC_READ_INFO_REQ              = MSG_ID(BASC, 0x02),
    /// Read Characteristic Value Request
    BASC_READ_INFO_RSP              = MSG_ID(BASC, 0x03),

    /// Write Battery Level Notification Configuration Value request
    // BASC_BATT_LEVEL_NTF_CFG_REQ     = MSG_ID(BASC, 0x04),
    /// Write Battery Level Notification Configuration Value response
    BASC_BATT_LEVEL_NTF_CFG_RSP     = MSG_ID(BASC, 0x05),

    /// Indicate to APP that the Battery Level value has been received
    BASC_BATT_LEVEL_IND             = MSG_ID(BASC, 0x06),
};
#endif

void xc_basc_enbale_req()
{
    //send msg
    BASC_ENABLE_REQ
}

void xc_basc_read_info_req()
{
    //send msg
    BASC_READ_INFO_REQ
}

void xc_basc_batt_leval_ntf_cfg_req()
{
    //send msg
    BASC_BATT_LEVEL_NTF_CFG_REQ
}



/// Default State handlers definition
KE_MSG_HANDLER_TAB(basc)
{
    // Note: all messages must be sorted in ID ascending order

    {BASC_ENABLE_RSP,               (ke_msg_func_t) xxx_handler             },
    {BASC_READ_INFO_RSP,            (ke_msg_func_t) xxx_handler          },
    {BASC_BATT_LEVEL_NTF_CFG_RSP,   (ke_msg_func_t) xxx_handler },
    {BASC_BATT_LEVEL_IND,   (ke_msg_func_t) xxx_handler },
};


