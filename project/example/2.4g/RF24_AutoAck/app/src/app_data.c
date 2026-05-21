

#include "app_data.h"
#include "rtt_platform.h"
#include "xc_drv_gpio.h"

uint8_t addr_buff[5]     = {0};
uint8_t ack_pid          = 0;
uint8_t rf_send_ack_stat = TX_DATA_INVALID;
uint16_t rf_addr_crc     = 0;
uint8_t ack_buff[128]    = {0};
uint8_t panchip_addr_whiten;
uint8_t panchip_contorl_whiten;

/**
 * @brief       Rf 2.4g get addr
 * @param       uint8_t *addr_buff
 *
 * @retval      void
 */
void rf_addr_map(uint8_t *addr_buff)
{
    uint8_t addr_xsb = (XC_RF_2_4G->CFG_TOP >> 11) & (0x1);
    LOGI("addr_xsb %02x\r\n", addr_xsb);
    if (!addr_xsb) {
        addr_buff[0] = (XC_RF_2_4G->TX_ADDR_L >> 0) & 0xff;
        addr_buff[1] = (XC_RF_2_4G->TX_ADDR_L >> 8) & 0xff;
        addr_buff[2] = (XC_RF_2_4G->TX_ADDR_L >> 16) & 0xff;
        addr_buff[3] = (XC_RF_2_4G->TX_ADDR_L >> 24) & 0xff;
        addr_buff[4] = (XC_RF_2_4G->TX_ADDR_H >> 0) & 0xff;
    } else {
        addr_buff[1] = (XC_RF_2_4G->TX_ADDR_L >> 24) & 0xff;
        addr_buff[2] = (XC_RF_2_4G->TX_ADDR_L >> 16) & 0xff;
        addr_buff[3] = (XC_RF_2_4G->TX_ADDR_L >> 8) & 0xff;
        addr_buff[4] = (XC_RF_2_4G->TX_ADDR_L >> 0) & 0xff;
        addr_buff[0] = (XC_RF_2_4G->TX_ADDR_H >> 0) & 0xff;
    }
}

/**
 * @brief       Rf 2.4g get addr length
 * @param       uint8_t *addr_buff
 *
 * @retval      void
 */
uint8_t read_addr_wid(uint8_t *addr_buff)
{
    uint8_t addr_wid = 0;
    switch (XC_RF_2_4G->SETUP_AW & 0xff) {
        case 0xa5:
            addr_wid = 3;
#ifdef BEKEN_MODE
            addr_wid     = 5;
            addr_buff[3] = 0xe7;
            addr_buff[4] = 0xe7;
#endif
            break;

        case 0xaa:
            addr_wid = 4;
#ifdef BEKEN_MODE
            addr_wid     = 4;
            addr_buff[4] = 0xe7;
#endif
            break;

        case 0xaf:
            addr_wid = 5;
            break;

        default:
            addr_wid = 0;
            break;
    }

    return addr_wid;
}

/**
 * @brief       Rf 2.4g panchip ack data config
 * @param       uint8_t *addr_buff
 * @param       uint8_t *ack_buff_cfg
 * @param       uint8_t ack_payload_len
 * @retval      uint16_t ack_crc_data
 */
__RAM_CODE uint16_t rf_enhanced_package_grouping(uint8_t *data_buff, uint8_t data_len)
{
    uint16_t ack_control   = (data_len << RF_RECV_EXTEN_LEN);
    //    uint8_t ack_crc_buff[64]  = {0};
    uint16_t ack_crc_data  = 0;
    uint8_t temp_buff[64]  = {0};
    ack_pid               += 1;
#if (COMPATILBE_MODE == PAN2416)
    if (ack_pid > 1)
#else
    if (ack_pid > 3)
#endif
        ack_pid = 0;
    ack_control = (ack_control & ~(0x3 << 1)) | (ack_pid << DATA_CONTROL_BIT) | DATA_CONTROL_NOACK;

#if (COMPATILBE_MODE == PAN2416)
    /* 数据反序 */
    buff_bigandsmallend(data_buff, data_len);
#endif
    temp_buff[0] = ack_control >> DATA_CONTROL_BIT;
    temp_buff[1] = ((ack_control & DATA_ANALYSIS_BIT_L) << DATA_SPLICE_BIT) |
                   ((data_buff[0] >> DATA_CONTROL_BIT) & (~DATA_ANALYSIS_BIT_H));

    if (data_len == 0) {
        temp_buff[1] &= DATA_ANALYSIS_BIT_H;
    }

    /* 数据填入 */
    for (uint8_t i = 0; i < data_len; i++) {
        if (i == (data_len - 1)) {

            temp_buff[i + 2] = (data_buff[data_len - 1] & DATA_ANALYSIS_BIT_L) << DATA_SPLICE_BIT;
        } else {
            temp_buff[i + 2] =
                ((data_buff[i] & DATA_ANALYSIS_BIT_L) << DATA_SPLICE_BIT) | (data_buff[i + 1] >> DATA_CONTROL_BIT);
        }
    }

    for (uint8_t i = 0; i < data_len + RF_RECV_EXTEN_LEN; i++) {
        data_buff[i] = temp_buff[i];
    }

#if (1 == XINCX_2_4G_CRC_BYTE)
    ack_crc_data = crc8_rohc(ack_crc_buff, data_len + RF_RECV_EXTEN_LEN - 1, RF_CRC_INIT_VALUE, PACKET_ENHANCED);

    data_buff[data_len + 1] =
        (data_buff[data_len + 1] & DATA_ANALYSIS_BIT_H) | ((ack_crc_data >> DATA_CONTROL_BIT) & (~DATA_ANALYSIS_BIT_H));
    data_buff[data_len + 2] = (ack_crc_data << DATA_SPLICE_BIT) & (DATA_ANALYSIS_BIT_H);

    memset(&ack_buff[0], 0, sizeof(ack_buff));
    whiten_data(&ack_crc_buff[addr_len], data_len, PANCHIP_WHITEN_INIT_VAL);
    if (data_len < sizeof(ack_buff))
        memcpy(&ack_buff[0], &ack_crc_buff[0], data_len);
    else
        LOGI("err %s,%d\r\n", __func__, __LINE__);

#elif (2 == XINCX_2_4G_CRC_BYTE)
    /* 计算CRC */
    ack_crc_data = crc16_ccitt_false(data_buff, data_len + RF_RECV_EXTEN_LEN - 1, rf_addr_crc, PACKET_ENHANCED);

#if (COMPATILBE_MODE == PAN2416)
    /* CRC 取反 */
    ack_crc_data = ~ack_crc_data;
#endif
    /* CRC 放入数据包 */
    data_buff[data_len + 1] = (data_buff[data_len + 1] & DATA_ANALYSIS_BIT_H) |
                              ((ack_crc_data >> (DATA_CONTROL_BIT + BIT3)) & (~DATA_ANALYSIS_BIT_H));
    data_buff[data_len + 2] = (ack_crc_data >> DATA_CONTROL_BIT) & 0xff;
    data_buff[data_len + 3] =
        ((ack_crc_data & DATA_ANALYSIS_BIT_L) << DATA_SPLICE_BIT) | (SUPPLEMENTARY_DATA >> DATA_CONTROL_BIT);

#if (COMPATILBE_MODE == PAN2416)
    /* 白化数据 */
    whiten_data(&data_buff[0], data_len + 5, panchip_addr_whiten);
    data_buff[data_len + 3] = (data_buff[data_len + 3] & 0xf0) | 0x04;
#endif
    if (data_len + 1 < sizeof(ack_buff)) {
        for (uint8_t i = 0; i < data_len + 5; i++) {
            ack_buff[i] = data_buff[i];
        }
    } else
        LOGI("err %s,%d\r\n", __func__, __LINE__);

#endif
    return ack_crc_data;
}

/**
 * @brief       Rf 2.4g recv enhanced crc
 * @param       uint8_t *buff
 * @param       uint8_t buff_len
 * @retval      uint16_t crc data
 */
__RAM_CODE uint16_t rf_recv_dyn_crc(uint8_t *buff, uint8_t buff_len)
{
    uint8_t ack_crc_buff[64] = {0};
    for (uint8_t i = 0; i < buff_len; i++) {
        ack_crc_buff[i] = buff[i];
    }
    ack_crc_buff[buff_len - 1] &= DATA_ANALYSIS_BIT_H;
#if (1 == XINCX_2_4G_CRC_BYTE)
    return crc8_rohc(ack_crc_buff, buff_len, rf_addr_crc, PACKET_ENHANCED);
#elif (2 == XINCX_2_4G_CRC_BYTE)
    return crc16_ccitt_false(ack_crc_buff, buff_len, rf_addr_crc, PACKET_ENHANCED);
#endif
}

/**
 * @brief       Rf 2.4g recv enhanced packet data parsing
 * @param       uint8_t *buff
 * @param       uint8_t buff_len
 */
__RAM_CODE void rf_enhanced_packet(uint8_t *buff, uint8_t buff_len)
{
    uint8_t temp_buff[128] = {0};
    if (buff_len < sizeof(temp_buff))
        memcpy((char *)&temp_buff, (char *)buff, buff_len);
    else
        LOGI("err %s,%d\r\n", __func__, __LINE__);

    for (uint8_t i = 0; i < buff_len; i++) {
        buff[i] = ((temp_buff[i + 1] & (~DATA_ANALYSIS_BIT_H)) << DATA_CONTROL_BIT) |
                  ((temp_buff[i + 2] & DATA_ANALYSIS_BIT_H) >> DATA_SPLICE_BIT);
    }
}

/**
 * @brief       Rf 2.4g recv enhanced packet data acquisition and parsing
 * @param       uint8_t *buff
 * @retval      uint8_t len
 */
__RAM_CODE uint8_t rf_enhanced_recv_data(uint8_t *buff)
{
    uint16_t calc_crc_data = 0;
    uint16_t recv_crc_data = 0;
    uint8_t len            = 0;
    if ((XC_RF_2_4G->STATUS & MASK_RX_DR) == MASK_RX_DR) {
        CE_CTL_LOW;
        rf_wr_cmd(R_RX_PLOAD);
        /* Get control field */
        buff[0] = XC_RF_2_4G->RX_FIFO_DATA;
#if (COMPATILBE_MODE == PAN2416)
        panchip_contorl_whiten = whiten_data(&buff[0], 1, panchip_addr_whiten);
        len                    = ((buff[0] & 0xfe) >> 1);
#elif (COMPATILBE_MODE == BEKEN)
        len = ((buff[0] & 0xfe) >> 2);
#endif
        /* Get complete data */
        if (len > RF_RECV_AMX_LEN) {
            len = RF_RECV_AMX_LEN;
        }
        for (uint8_t i = 1; i < len + RF_RECV_EXTEN_LEN + 2; i++) {
            buff[i] = XC_RF_2_4G->RX_FIFO_DATA;
        }

        /* Clear FIFO and STATUS */
        rf_wr_cmd(FLUSH_RX);
        XC_RF_2_4G->STATUS = MASK_RX_DR;

#if (COMPATILBE_MODE == PAN2416)
        /* Bleaching */
        whiten_data(&buff[1], len + 5, panchip_contorl_whiten);
#endif
        /* CRC veify */
        calc_crc_data = rf_recv_dyn_crc(buff, len + RF_RECV_EXTEN_LEN - 1);
        recv_crc_data = ((buff[len + 1] & (~DATA_ANALYSIS_BIT_H)) << (DATA_CONTROL_BIT + BIT3)) |
                        ((buff[len + 2] & 0xff) << DATA_CONTROL_BIT) |
                        ((buff[len + 3] & DATA_ANALYSIS_BIT_H) >> DATA_SPLICE_BIT);

#if (COMPATILBE_MODE == PAN2416)
        recv_crc_data = ~recv_crc_data;
#endif
        if (recv_crc_data == calc_crc_data) {
            /* Verify correctly and parse the data */
            rf_enhanced_packet(buff, len + RF_RECV_EXTEN_LEN + 1);

#if (COMPATILBE_MODE == PAN2416)
            buff_bigandsmallend(buff, len + RF_RECV_EXTEN_LEN + 1);
#endif
            rf_send_ack_stat = TX_DATA_OK;
        } else {
            /* The verification failed and data was discarded. Procedure */
            memset(buff, 0, len);
            len = 0;
        }
    } else {
        rf_send_ack_stat = TX_RETRANS_MAX;
    }

    return len;
}
