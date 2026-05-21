#include "rf_compatible_normal.h"
uint16_t crc                = 0;
uint8_t panchip_data_length = XINCX_2_4G_PIPE0_LEN - XINCX_2_4G_CRC_BYTE;

uint16_t rf_addr_crc        = 0;
uint8_t panchip_addr_whiten;
uint8_t addr_buff[5] = {0};
uint32_t send_cnt    = 0;
uint32_t recv_cnt    = 0;

#if (XINCX_RF_MODE == TX_MODE)
bool rf24g_tx_irq_flag = true;
#elif(XINCX_RF_MODE == RX_MODE)
bool rf24g_tx_irq_flag = false;
#endif
bool rf24g_rx_irq_flag = false;
uint32_t recv_len;
uint8_t recv_buf[256];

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
 * @brief       RF 2.4g get address crc
 * @param       void
 * @retval      crc data
 */
uint16_t rf_get_addr_crc(void)
{
#if (1 == XINCX_2_4G_CRC_BYTE)
    return crc8_rohc(addr_buff, RF_ADDR_LEN, RF_CRC_INIT_VALUE, PACKET_NORMAL);
#elif (2 == XINCX_2_4G_CRC_BYTE)
    return crc16_ccitt_false(addr_buff, RF_ADDR_LEN, RF_CRC_INIT_VALUE, PACKET_NORMAL);
#endif
}

/**
 * @brief       Address whitening and writing
 * @param       void
 * @retval      uint8_t whiten_addr
 */
uint8_t rf_recv_addr(void)
{
    uint16_t whiten_addr = whiten_data((uint8_t *)addr_buff, RF_ADDR_LEN, PANCHIP_WHITEN_INIT_VAL);

    /* Set PTX address */
    set_rf_txaddr((addr_buff[0] << 0) | (addr_buff[1] << 8) | (addr_buff[2] << 16) | (addr_buff[3] << 24),
                  (addr_buff[4]));
    /* Set PRX address */
    set_rf_pipe0_rxaddr((addr_buff[0] << 0) | (addr_buff[1] << 8) | (addr_buff[2] << 16) | (addr_buff[3] << 24),
                        (addr_buff[4]));
    return whiten_addr;
}

void rf_compatible_config(void)
{
#if (XINCX_RF_COMPATIBILITY_MODE == BELKEN_PACKET)
#if XC62XX
    set_rf_retr(XINCX_2_4G_RETRANS_CNT, XINCX_2_4G_RETRANS_DELAY);

    XC_RF_2_4G->FEATURE &= ~(1 << 5);

    rf_set_ack_type(1);

    rf_set_freq_dev(RF_FREQ_DEV);
#endif
#elif (XINCX_RF_COMPATIBILITY_MODE == PANCHIP_PACKET)

    XC_RF_2_4G->FEATURE  |= (1 << 11) | (2 << 12) | (1 << 14) | (1 << 18);
    XC_RF_2_4G->PREAMBLE  = 0x710f55;

    /* 白化cc2500、同步字中断、CRC中断 */
    XC_RF_2_4G->CFG_TOP  |= (1 << 30) | (1 << 22);
    /* get addr */
    rf_addr_map(addr_buff);
    /* Calculate the CRC of the address block */
    rf_addr_crc         = rf_get_addr_crc();
    /* The address range is whitened and the whitened address is rewritten */
    panchip_addr_whiten = rf_recv_addr();
#if XC62XX
    rf_set_whiten_value(panchip_addr_whiten);
    rf_set_fifo_len(1);
#else
    XC_RF_2_4G->FEATURE |= (1 << 5);
    XC_RF_2_4G->CFG_TOP &= ~(0x7f << 23);
    XC_RF_2_4G->CFG_TOP |= (panchip_addr_whiten << 23);
#endif
    set_rf_crc(CRC_0BYTE);
#endif
}

uint8_t rf_panchip_normal_recv_data_cfg(uint8_t *buff, uint8_t len)
{
    if (len == 0) {
        return 1;
    }

    uint16_t crc_data = 0;
    /* Whiten */
    whiten_data(buff, len + 2, panchip_addr_whiten);
    /* CRC */
    crc      = ~crc16_ccitt_false(buff, len, rf_addr_crc, PACKET_NORMAL);
    crc_data = ((buff[len] << 8) | (buff[len + 1]));

    if (crc == crc_data) {
        buff_bigandsmallend(buff, len);
    } else {
        len = 0;
    }

    return len;
}

uint8_t rf_panchip_normal_send_data_cfg(uint8_t *buff, uint8_t len)
{
    if (len == 0) {
        return 1;
    }

    buff_bigandsmallend(buff, len);
    crc                           = ~crc16_ccitt_false(buff, panchip_data_length, rf_addr_crc, PACKET_NORMAL);

    buff[panchip_data_length]     = (crc >> 8) & 0xff;
    buff[panchip_data_length + 1] = crc & 0xff;

    /* Whiten */
    whiten_data(buff, len + 2, panchip_addr_whiten);

    return 0;
}

void rf_24g_rx_dr_cb(void)
{
    
    /* stop RF */
	CE_CTL_LOW;
	
    recv_len = rf_rx_packet( recv_buf);
    rf24g_rx_irq_flag = true;
	
	/* start RF */
	CE_CTL_HIGH;
}

uint32_t rf_rx_normal_manage(void)
{
    if (rf24g_rx_irq_flag) {
        rf24g_rx_irq_flag = false;
        /* Entering standby mode */
        CE_CTL_LOW;
        uint8_t len = recv_len;

#if (DEBUG_PIN)
        xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_SET);
#endif
        len = rf_panchip_normal_recv_data_cfg(recv_buf, len - 2);
        if (len) {
#if (DEBUG_PIN)
            xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_SET);
#endif
            // rf_buff_info(recv_buf, len);
            /* Receive Count */
            recv_cnt++;
            LOGI("recv:%d, len:%d\r\n", recv_cnt, len);

            /* Receive read data buffer reset */
            memset(recv_buf, 0, len);
            len = 0;
        }

#if (DEBUG_PIN)
        xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_RESET);
        xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_RESET);
#endif
        /* Entering the receiver */
        CE_CTL_HIGH;
    }
    return 0;
}

uint32_t rf_tx_normal_manage(uint8_t *buff, uint8_t length)
{
    if (rf24g_tx_irq_flag) {
        rf24g_tx_irq_flag = false;
        buff[0]           = send_cnt++;
        /* Filling in software frame number */
        LOGI("data len:%d, send_cnt:%d\n", length - XINCX_2_4G_CRC_BYTE, send_cnt);
        // rf_buff_info(buff, length);
        rf_panchip_normal_send_data_cfg(buff, length - XINCX_2_4G_CRC_BYTE);
        /* data transmission */
        rf_tx_packet(buff, length);
    }
    return 0;
}
