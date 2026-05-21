
#include "app_rf.h"
rf_timer_stat_t timer_stat = RF_FREE_TIMER_INTER;
#define TEST_PIN_USB 1

uint8_t ret             = TX_DATA_INVALID;
uint32_t count          = 0;
uint32_t send_ok        = 0;
uint32_t send_max       = 0;

uint8_t rf_ack_len      = ACK_LEN;
uint16_t recv_crc_data  = 0;
uint16_t calc_crc_data  = 0;

bool rf_send_timer_flag = false;
bool rf_recv_timer_flag = false;

bool rf_prx_ack_flag    = false;

uint8_t data_len        = 0;

rf_data_typedef_t rf_data_t;

uint8_t send_buff[35]   = {0};
uint32_t send_cnt       = 0;
uint32_t recv_timer_cnt = 0;
uint32_t recv_crc_err   = 0;
uint32_t recv_crc_ok    = 0;
uint32_t recv_cnt       = 0;
extern uint8_t rf_send_ack_stat;

Timer_InitCfg_t timer_cfg = {
    .timer_src_clk = TIMER_CLK_SRC_32M_DIV,
    .timer_div_clk = TIMER_DIV_CLK_16MHzOr16K,
};

// #if DEBUG_PIN

/**
 * @brief       Test pin config
 * @param       void
 * @retval      void
 */
void gpio_test(void)
{
    // LOGI("gpio\r\n");
    GPIO_InitCfg_t gpio_cfg;
    gpio_cfg.Mux    = GPIO_Mux0;
    gpio_cfg.FunSel = GPIO_Dx;
    gpio_cfg.Pull   = GPIO_PULLDOWN;
    gpio_cfg.Int    = NOT_INT;
    gpio_cfg.Dir    = GPIO_DIR_OUTPUT;
    // #if TEST_PIN_NO_USB
    gpio_cfg.Pin    = TEST_PIN_1;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = TEST_PIN_2;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = TEST_PIN_3;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = TEST_PIN_5;
    xc_gpio_init(&gpio_cfg);
    // #endif

    gpio_cfg.Pin = TEST_PIN_4;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = TEST_PIN_6;
    xc_gpio_init(&gpio_cfg);
    // #if TEST_PIN_NO_USB
    gpio_cfg.Pin = TEST_PIN_7;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = TEST_PIN_8;
    xc_gpio_init(&gpio_cfg);
    // #endif
    xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_3, GPIO_PIN_RESET);
    // xc_gpio_write_pin(GPIO_9, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_5, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_6, GPIO_PIN_RESET);
    xc_gpio_write_pin(TEST_PIN_7, GPIO_PIN_RESET);

    xc_gpio_write_pin(TEST_PIN_8, GPIO_PIN_RESET);

    gpio_cfg.Pull = GPIO_PULLDOWN;
    gpio_cfg.Dir  = GPIO_DIR_INPUT;
    gpio_cfg.Pin  = GPIO_4;
    xc_gpio_init(&gpio_cfg);
}
// #endif // DEBUG_PIN

/**
 * @brief       RF 2.4g DEBUG PIN config
 * @param       uint8_t gpio_id - The parameters can be GPIO 2 ~ 9, GPIO 18 ~ 25, and GPIO 14
 * @retval      void
 */
void rf_debug_pin(uint8_t gpio_id)
{
    uint32_t val;

    val                                       = (*(volatile unsigned int *)(0x53022040));
    val                                      |= 0x7 << 4;
    (*(volatile unsigned int *)(0x53022040))  = val; // TPORT_DATA0_SEL set

    val                                       = (*(volatile unsigned int *)(0x53023010));
    val                                      &= ~(3 << 28);

    val                                      |= (0xa << 16 | 1 << 24 | 2 << 28); // 0xc
    (*(volatile unsigned int *)(0x53023010))  = val;                             // diag_sel[3:0] set

    LOGI("after 0x53022040=0x%x, 0x53022010=0x%x\n", *(volatile unsigned int *)(0x53022040),
         *(volatile unsigned int *)(0x53023010));

    uint32_t addr_val = 0;
    switch (gpio_id) {
        case GPIO_3:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000170;
            break;
        case GPIO_4:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000174;
            break;
        case GPIO_2:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux2); // en test_pin[8]
            addr_val = 0x40000178;
            break;
        case GPIO_6:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x4000017c;
            break;
        case GPIO_7:
        case GPIO_20:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000180;
            break;
        case GPIO_8:
        case GPIO_21:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000184;
            break;
        case GPIO_9:
        case GPIO_14:
        case GPIO_22:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000188;
            break;
        case GPIO_18:
        case GPIO_23:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x4000018c;
            break;
        case GPIO_19:
        case GPIO_24:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000190;
            break;
        case GPIO_12:
        case GPIO_25:
            xc_gpio_fun_sel(gpio_id, GPIO_Dx);
            xc_gpio_mux_ctl(gpio_id, GPIO_Mux3); // en test_pin[8]
            addr_val = 0x40000194;
            break;
        default:
            LOGI("test pin id error\n");
            break;
    }
    *((uint32_t volatile *)addr_val) = 7;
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

///**
// * @brief       RF 2.4g buff info
// * @param       uint8_t * - buff
// *              uint8_t len
// * @retval      void
// */
// void rf_buff_info(uint8_t *buff, uint8_t len)
//{
//    for (uint8_t i = 0; i < len; i++)
//        LOGI("%02x ", buff[i]);
//    LOGI("\r\n");
//}

/**
 * @brief       RF 2.4g panchip tx data config
 * @param       uint8_t  *buff
 * @param       uint8_t  *data_buff
 * @param       uint8_t  data_len
 * @retval      uint16_t crc data
 */
__RAM_CODE void rf_rx_ack_payload_event(uint8_t *buff, uint8_t len)
{
    //    /* ACK data filling  */
    //    rf_data_config(ack_buff, len);
    /* Dynamic packet grouping */
    rf_enhanced_package_grouping(buff, len);
    /* ACK pyaload data fill FIFO */
    rf_recv_sf_ack_payload(buff, len);
}

/**
 * @brief       RF 2.4g setting agc
 * @param       uint8_t  adc_rssi_mean
 * @param       uint8_t  agc_gain_delay
 * @retval      void
 */
void rf_set_agc(uint8_t adc_rssi_mean, uint8_t agc_gain_delay)
{
    XC_RF_2_4G->AGC_SETTING &= ~(0xf << 16);
    XC_RF_2_4G->AGC_SETTING |= (adc_rssi_mean << 16) | (agc_gain_delay << 18);
}

/**
 * @brief       RF 2.4g pwr down and up
 * @param       void
 * @retval      void
 */
void rf_pwr_down_up(void)
{
    XC_RF_2_4G->CFG_TOP &= ~(1 << 1);
    XC_RF_2_4G->CFG_TOP |= (1 << 1);
}

__RAM_CODE uint8_t rf_tx2rx_payload_event(rf_data_typedef_t *rf_data, uint8_t *ack_buff)
{

    uint8_t send_len       = rf_data->data_length + 5;
    /* Modulation frequency offset */
    XC_RF_2_4G->TXPROC_CFG = ((XC_RF_2_4G->TXPROC_CFG & (~0x1FF)) | RF_FREQ_SEND_DEV);
    /* Set receive length */
    set_rf_pipe_rx_payLen(send_len, send_len, send_len, send_len, send_len, send_len);
    /* Set send mode */
    set_rf_mode(TX_MODE);
    /* Set the sending frequency */
    set_rf_channel(XINCX_2_4G_CHANNEL);
    /* data transmission */
    rf_enhanced_package_grouping(send_buff, rf_data->data_length);
#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_SET);
#endif
    ret = rf_tx_event(send_buff, send_len);
    CE_CTL_LOW;
    /* txlo spi en,1=work,默认0 */
    XC_BT_RF->ana31_reg_l &= ~(1 << 5);
    XC_BT_RF->ana31_reg_l &= ~(1 << 4);

#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_RESET);
#endif
#if 1
    /* Modulation frequency offset */
    XC_RF_2_4G->TXPROC_CFG = ((XC_RF_2_4G->TXPROC_CFG & (~0x1FF)) | RF_FREQ_RECV_DEV);
    /* 切换到接收模式 */
    rf_set_rx_mode(XINCX_2_4G_CHANNEL, XINCX_2_4G_PIPE0_LEN + 5);
#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_3, GPIO_PIN_SET);
#endif

    /* 等待接收ACK数据 */
#if (COMPATILBE_MODE == PANCHIP_PACKET)
    delay_ms(3);
#else
    delay_ms(2);
#endif
    do {
        if (recv_timer_cnt >= (RF_RECV_TIMER + 5)) {
            rf_send_ack_stat = TX_RETRANS_MAX;
            break;
        }
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_SET);
#endif // DEBUG_PIN
        delay_us(BIT_TIMER);
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_RESET);
#endif // DEBUG_PIN

        recv_len = rf_enhanced_recv_data(ack_buff);

        if (rf_send_ack_stat == TX_DATA_OK) {
            recv_cnt += 1;
            break;
        } else if (rf_send_ack_stat == TX_RETRANS_MAX) {
            break;
        }
        recv_timer_cnt += 1;
    } while (!recv_len);
    CE_CTL_LOW;
    rf_send_ack_stat = TX_DATA_INVALID;
    rf_wr_cmd(FLUSH_RX);
#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_3, GPIO_PIN_RESET);
#endif // DEBUG_PIN

#endif
    recv_timer_cnt = 0;
    return recv_len;
}
#if (XINCX_RF_COMPATIBILITY_MODE == PANCHIP_PACKET)
/**
 * @brief       Timer initialize
 * @param       uint8_t  timer_id
 * @param       uint32_t timer_cnt
 * @retval      void
 */
void timer_init(uint8_t timer_id, uint32_t timer_cnt)
{

#if !XINCX_RF_MODE
    timer_cfg.timer_mode = TIMER_MODE_CYCLE; // TIMER_MODE_CYCLE//TIMER_MODE_SINGLE
#else
    timer_cfg.timer_mode = TIMER_MODE_CYCLE; // TIMER_MODE_CYCLE//TIMER_MODE_SINGLE
#endif
    xc_timer_init(timer_id, &timer_cfg);
    xc_timer_set_value(timer_id, timer_cnt);
}

/**
 * @brief       RF 2.4g tx maage
 * @param       rf_data_typedef_t  *rf_data,
 * @retval      uint32_t rf_data->cnt
 */
__RAM_CODE uint32_t rf_tx_manage(rf_data_typedef_t *rf_data)
{
    uint8_t ack_buff[64]     = {0};

    static uint32_t send_cnt = 0;
    if (send_cnt < XC_SEND_NUM) {
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_SET);
#endif
        rf_send_timer_flag    = false;

        rf_data->cnt         += 1;
        /* Filling in software frame number */
        rf_data->data_length  = 32;

        rf_data_config(send_buff, rf_data->data_length);

        uint8_t ack_len  = rf_tx2rx_payload_event(rf_data, ack_buff);

        send_cnt        += 1;

        LOGI("send_cnt:%d, recv_cnt:%d, recv_len:%d\r\n", send_cnt, recv_cnt, ack_len);
        LOGI("ack data(len:%d):%02x\n\n", ack_len, ack_buff[0]);
        // rf_buff_info(ack_buff, ack_len);
        memset(rf_data->buff, 0, sizeof(rf_data->buff));
        memset(ack_buff, 0xff, sizeof(ack_buff));
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_RESET);
#endif
        rf_send_ack_stat = TX_DATA_INVALID;
    }
    if (send_cnt == XC_SEND_NUM) {
        rf_data->cnt += 1;
        send_cnt     += 1;
        /* Turn off the send timer */
        xc_timer_stop(RF_TX_TIMERx);
    }

    return rf_data->cnt;
}

/**
 * @brief       timer0 callback
 * @param       void *context
 * @retval      void
 */
__RAM_CODE void timer0_callback(void *context)
{
#if XINCX_RF_MODE
    xc_timer_stop(RF_RX_TIMERx);
    switch (timer_stat) {
        case RF_SEND_TIMER_INTER /* 动态 ACk 发射完成 */:
            /* code */
            timer_stat = RF_FREE_TIMER_INTER;
#if DEBUG_PIN
            // xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_SET);
#endif // DEBUG_PIN
#if DEBUG_PIN
            xc_gpio_write_pin(TEST_PIN_5, GPIO_PIN_RESET);
#endif
            CE_CTL_LOW;
            /* txlo spi en,1=work,默认0 */
            XC_BT_RF->ana31_reg_l &= ~(1 << 5);
            XC_BT_RF->ana31_reg_l &= ~(1 << 4);
            rf_prx_ack_flag        = true;

            if (recv_len <= BUFF_LEN_MAX) {
            } else {
                LOGI("err %s,%d\r\n", __func__, __LINE__);
            }

#if DEBUG_PIN
            xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_RESET);
#endif // DEBUG_PIN
            break;

        case RF_RECV_TIMER_INTER /* 动态收包完成 */:
            /* code */
            xc_timer_stop(RF_RX_TIMERx);
            timer_stat = RF_FREE_TIMER_INTER;
#if DEBUG_PIN
            xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_RESET);
#endif // DEBUG_PIN

            for (uint8_t i = 1; i < recv_len + RF_RECV_EXTEN_LEN + 1; i++) {
                rf_data_t.buff[i] = XC_RF_2_4G->RX_FIFO_DATA;
            }
            CE_CTL_LOW;
            rf_wr_cmd(FLUSH_RX);
            XC_RF_2_4G->STATUS |= MASK_RX_DR | MASK_RX_SYNC;

            NVIC_EnableIRQ(RF24G_IRQn);
            // rf_buff_info(rf_data_t.buff, recv_len+10);
            xc_rf_send_ack(rf_data_t.buff, recv_len);
            recv_cnt += 1;
            break;
        case RF_FREE_TIMER_INTER /* 其他状态 */:
            rf_set_rx_mode(XINCX_2_4G_CHANNEL, XINCX_2_4G_PIPE0_LEN);
            /* code */
            break;

        default:
            break;
    }

#else
    rf_send_timer_flag = true;
#endif
}
#endif
/**
 * @brief       RF 2.4g software send ack packet
 * @param       uint8_t *buff
 * @param       uint8_t recv_len
 * @retval      void
 */
__RAM_CODE void xc_rf_send_ack(uint8_t *buff, uint8_t recv_len)
{
#if (1 == XINCX_2_4G_CRC_BYTE)
    /* Set the length of the data to be sent */
    set_rf_pipe_rx_payLen(rf_ack_len + RF_RECV_EXTEN_LEN, rf_ack_len + RF_RECV_EXTEN_LEN,
                          rf_ack_len + RF_RECV_EXTEN_LEN, rf_ack_len + RF_RECV_EXTEN_LEN,
                          rf_ack_len + RF_RECV_EXTEN_LEN, rf_ack_len + RF_RECV_EXTEN_LEN);
    /* Set send mode */
    set_rf_mode(TX_MODE);
    /* Set the transmission frequency */
    set_rf_channel(XINCX_2_4G_CHANNEL);
    CE_CTL_HIGH;
    /* txlo spi en,1=work,默认0 */
    XC_BT_RF->ana31_reg_l |= (1 << 5);
    /* Theoretical CRC calculation of received data */
    calc_crc_data          = rf_recv_dyn_crc(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN - 1);
    /* Get the actual CRC for receiving data */
    recv_crc_data          = ((rf_data_t.buff[recv_len + 1] & (~BIT7)) << DATA_CONTROL_BIT) |
                    ((rf_data_t.buff[recv_len + 2] & BIT7) >> DATA_SPLICE_BIT);
    /* txlo spi en,1=work,默认0 */
    XC_BT_RF->ana31_reg_l |= (1 << 4);
    /* CRC check */
    if (calc_crc_data == recv_crc_data) {
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_SET);
#endif // DEBUG_PIN
        /* Wait for sending to complete */
        xc_timer_set_value(RF_RX_TIMERx, 10 + (rf_ack_len + 9) * BIT_TIMER);
        xc_timer_start(RF_RX_TIMERx);
        /* Data parsing */
        rf_enhanced_packet(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN - 1);

#elif (2 == XINCX_2_4G_CRC_BYTE)

    set_rf_pipe_rx_payLen(rf_ack_len + RF_RECV_EXTEN_LEN + 2, rf_ack_len + RF_RECV_EXTEN_LEN + 2,
                          rf_ack_len + RF_RECV_EXTEN_LEN + 2, rf_ack_len + RF_RECV_EXTEN_LEN + 2,
                          rf_ack_len + RF_RECV_EXTEN_LEN + 2, rf_ack_len + RF_RECV_EXTEN_LEN + 2);
    set_rf_mode(TX_MODE);

    /* 调制频偏 */
    XC_RF_2_4G->TXPROC_CFG = ((XC_RF_2_4G->TXPROC_CFG & (~0x1FF)) | RF_FREQ_SEND_DEV);
    set_rf_channel(XINCX_2_4G_CHANNEL);
    /* 发射 ACk */
    CE_CTL_HIGH;
    /* txlo spi en,1=work,默认0 */
    XC_BT_RF->ana31_reg_l |= (1 << 5);

#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_5, GPIO_PIN_SET);
#endif // DEBUG_PIN

#if (COMPATILBE_MODE == PANCHIP_PACKET)
    whiten_data(&rf_data_t.buff[1], recv_len + RF_RECV_EXTEN_LEN, panchip_contorl_whiten);
#endif //(COMPATILBE_MODE == PAN2416)

#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_5, GPIO_PIN_RESET);

    xc_gpio_write_pin(TEST_PIN_6, GPIO_PIN_SET);
#endif // DEBUG_PIN
    calc_crc_data = rf_recv_dyn_crc(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN - 1);
    recv_crc_data = ((rf_data_t.buff[recv_len + 1] & (~DATA_ANALYSIS_BIT_H)) << (DATA_CONTROL_BIT + BIT3)) |
                    ((rf_data_t.buff[recv_len + 2] & 0xff) << DATA_CONTROL_BIT) |
                    ((rf_data_t.buff[recv_len + 3] & DATA_ANALYSIS_BIT_H) >> DATA_SPLICE_BIT);
    // rf_enhanced_packet(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN - 1);
    // rf_buff_info(rf_data_t.buff, recv_len + 3);
    /* txlo spi en,1=work,默认0 */
    XC_BT_RF->ana31_reg_l |= (1 << 4);
#if (COMPATILBE_MODE == PANCHIP_PACKET)
    recv_crc_data = ~recv_crc_data;
#endif //(COMPATILBE_MODE == PANCHIP_PACKET)
    //    LOGI("calc_crc_data:0x%02x,recv_crc_data:0x%02x\nrecv_len:%d\n panchip_addr_whiten:%02x\n", calc_crc_data,
    //         recv_crc_data, recv_len, panchip_addr_whiten);
    if (calc_crc_data == recv_crc_data) { /* CRC正确，继续发射ACK*/
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_4, GPIO_PIN_SET);
#endif // DEBUG_PIN

#if (BEKEN_PACKET == COMPATILBE_MODE)

        rf_enhanced_packet(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN - 1);
        /* Wait for sending to complete */
        xc_timer_stop(RF_RX_TIMERx);
        xc_timer_set_value(RF_RX_TIMERx, (rf_ack_len + 10) * BIT_TIMER);

#elif (COMPATILBE_MODE == PANCHIP_PACKET)
        /* Wait for sending to complete */
        xc_timer_set_value(RF_RX_TIMERx, 120 + (rf_ack_len + 3 + 5 + 4) * BIT_TIMER);
        /* Albino data is parsed into valid data */
        rf_enhanced_packet(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN + 1);
        buff_bigandsmallend(rf_data_t.buff, recv_len + RF_RECV_EXTEN_LEN + 1);
#endif

        xc_timer_start(RF_RX_TIMERx);
#if DEBUG_PIN
        xc_gpio_write_pin(TEST_PIN_5, GPIO_PIN_SET);
#endif
        timer_stat   = RF_SEND_TIMER_INTER;
        recv_crc_ok += 1;
#endif
    } else { /* CRC错误，停止发射ACK并重新填入ACK数据，转接收模式 */
        CE_CTL_LOW;
        /* txlo spi en,1=work,默认0 */
        XC_BT_RF->ana31_reg_l &= ~(1 << 5);
        XC_BT_RF->ana31_reg_l &= ~(1 << 4);
        memset(rf_data_t.buff, 0, recv_len);
        recv_len = 0;
        rf_wr_cmd(FLUSH_RX);
        rf_data_config(ack_buff, rf_ack_len);
        /* ACK data config */
        rf_rx_ack_payload_event(ack_buff, rf_ack_len); // 96MHz 32bytes 402us
        rf_set_rx_mode(XINCX_2_4G_CHANNEL, XINCX_2_4G_PIPE0_LEN);
        timer_stat    = RF_FREE_TIMER_INTER;
        recv_crc_err += 1;
    }
#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_6, GPIO_PIN_RESET);
#endif

#if DEBUG_PIN
    // xc_gpio_write_pin(TEST_PIN_3, GPIO_PIN_RESET);
#endif // DEBUG_PIN
}

/**
 * @brief       Set rf 2.4g rx mode
 * @param       uint16_t channel
 * @retval      void
 */
__RAM_CODE void rf_set_rx_mode(uint16_t channel, uint16_t fifo_len)
{
    CE_CTL_LOW;
#if DEBUG_PIN
    // xc_gpio_write_pin(TEST_PIN_7, GPIO_PIN_SET);
#endif // DEBUG_PIN
    /* 调制频偏 */
    XC_RF_2_4G->TXPROC_CFG = ((XC_RF_2_4G->TXPROC_CFG & (~0x1FF)) | RF_FREQ_RECV_DEV);
    /* Set receive length */
    set_rf_pipe_rx_payLen(fifo_len, fifo_len, fifo_len, fifo_len, fifo_len, fifo_len);
    /* Set recv mode */
    set_rf_mode(RX_MODE);
    /* Set the receiving frequency */
    set_rf_channel(channel);
    /* AFC manual configuration */
    set_rf_afc();

    rf_wr_cmd(FLUSH_RX);
    XC_RF_2_4G->STATUS |= MASK_RX_DR;
#if DEBUG_PIN
    // xc_gpio_write_pin(TEST_PIN_7, GPIO_PIN_RESET);
#endif
    CE_CTL_HIGH;
}

/**
 * @brief       rf 2.4g enhanced pack data loading fifo
 * @param       uint8_t *buff
 * @param       uint8_t len
 * @retval      void
 */
__RAM_CODE void rf_recv_sf_ack_payload(uint8_t *buff, uint8_t len)
{
    rf_wr_cmd(FLUSH_TX);
    XC_RF_2_4G->STATUS = MASK_TX_DS | MASK_MAX_RT;
    rf_wr_cmd(W_TX_PLOAD);
#if (1 == XINCX_2_4G_CRC_BYTE)
    for (uint8_t i = 0; i < rf_ack_len + RF_RECV_EXTEN_LEN; i++)
        XC_RF_2_4G->TX_FIFO_DATA = ack_buff[i];
#elif (2 == XINCX_2_4G_CRC_BYTE)
    for (uint8_t i = 0; i < rf_ack_len + RF_RECV_EXTEN_LEN + 1; i++) {
        XC_RF_2_4G->TX_FIFO_DATA = ack_buff[i];
    }

#endif
}

/**
 * @brief       rf 2.4g enhanced pack data loading fifo
 * @param       uint8_t *buff
 * @param       uint8_t len
 * @retval      void
 */
__RAM_CODE uint8_t rf_recv_enhanced_data(uint8_t *buff)
{

#if (XINCX_RF_TRANS_RATE == RATE_250K)
    delay_us(60);
#endif
    rf_wr_cmd(R_RX_PLOAD);
    delay_us(BIT_TIMER * 3); // 接收第1字节
    rf_data_t.buff[0] = XC_RF_2_4G->RX_FIFO_DATA;
    /* 获取动态包长度 */
#if (COMPATILBE_MODE == PANCHIP_PACKET)
    panchip_contorl_whiten = whiten_data(&rf_data_t.buff[0], 1, panchip_addr_whiten);
    recv_len               = rf_data_t.buff[0] >> 1;
#else
    recv_len = rf_data_t.buff[0] >> 2;
#endif
    if (recv_len > RF_RECV_AMX_LEN) {
        recv_len = RF_RECV_AMX_LEN;
        XC_RF_2_4G->RX_PW_Px_L =
            (recv_len + RF_RECV_EXTEN_LEN + EXTEND_LEN) | ((recv_len + RF_RECV_EXTEN_LEN + EXTEND_LEN) << 8);
    }

    if (!recv_len) {
        CE_CTL_LOW;
        rf_wr_cmd(FLUSH_RX);
        rf_data_config(ack_buff, rf_ack_len);
        /* ACK data config */
        rf_rx_ack_payload_event(ack_buff, rf_ack_len); // 96MHz 32bytes 402us
        CE_CTL_HIGH;
        return 0;
    }
    XC_RF_2_4G->RX_PW_Px_L =
        (recv_len + RF_RECV_EXTEN_LEN + EXTEND_LEN) | ((recv_len + RF_RECV_EXTEN_LEN + EXTEND_LEN) << 8);
    /* timer 定时退出接收 */
#if (COMPATILBE_MODE == PANCHIP_PACKET)
    xc_timer_set_value(RF_RX_TIMERx, (recv_len + 1 + RF_RECV_EXTEN_LEN) * BIT_TIMER + ACK_DELAY);
    xc_timer_start(RF_RX_TIMERx);
#else
    xc_timer_set_value(RF_RX_TIMERx, (recv_len + 2) * BIT_TIMER + ACK_DELAY);
    xc_timer_start(RF_RX_TIMERx);
#endif
    timer_stat = RF_RECV_TIMER_INTER;

#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_2, GPIO_PIN_SET);
#endif // DEBUG_PIN
    return recv_len;
}

/**
 * @brief       Receive data processing and start replying ACK
 * @param       void
 * @retval      void
 */
__RAM_CODE void rf_pwm_recv_data(void)
{
    NVIC_DisableIRQ(RF24G_IRQn); //
    xc_timer_stop(RF_RX_TIMERx);
    rf_prx_ack_flag = false;
#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_SET);
#endif // DEBUG_PIN

    rf_recv_enhanced_data(rf_data_t.buff);

#if DEBUG_PIN
    xc_gpio_write_pin(TEST_PIN_1, GPIO_PIN_RESET);
#endif // DEBUG_PIN
}

#if (XINCX_RF_COMPATIBILITY_MODE == PANCHIP_PACKET)
void rf_24g_callback(void *context)
{
    uint16_t rf_stat = XC_RF_2_4G->STATUS;
#ifdef XC62XX
    if (rf_stat & MASK_RX_SYNC) {
        // XC_RF_2_4G->STATUS |= MASK_RX_SYNC;
        // printf("-----------------------------1\n");
        XC_RF_2_4G->STATUS |= MASK_RX_SYNC;
        rf_pwm_recv_data();
    }

    if (rf_stat & MASK_PBT_CRC_FAIL) {
        XC_RF_2_4G->STATUS |= MASK_PBT_CRC_FAIL;
    }

#endif

    //     /* Reception is interrupted when it completes */
    //     if (rf_stat & MASK_RX_DR) {
    //         rf24g_rx_irq_flag = true;

    //         CE_CTL_LOW;
    // #if (1 == XINCX_RF_ADV_NVIC_MODE)
    //         recv_len = rf_rx_event(recv_adv_buf);
    // #endif // XINCX_RF_ADV_NVIC_MODE

    // #if (1 == XINCX_RF_NVIC_MODE)
    //         recv_len = rf_rx_event(recv_buf);
    // #endif // XINCX_RF_NVIC_MODE
    //         XC_RF_2_4G->STATUS |= MASK_RX_DR;
    // #ifdef XC62XX
    //         XC_RF_2_4G->STATUS |= MASK_RX_SYNC;
    // #endif
    //     }

    /* The sending is interrupted when it completes */
    if (rf_stat & MASK_TX_DS) {
        rf24g_tx_irq_flag   = true;
        tx_stat             = TX_DATA_OK;
        XC_RF_2_4G->STATUS |= MASK_TX_DS;
    }

    /* The launch timeout is interrupted */
    if (rf_stat & MASK_MAX_RT) {
        rf24g_tx_irq_flag   = true;
        tx_stat             = TX_RETRANS_MAX;
        XC_RF_2_4G->STATUS |= MASK_MAX_RT;
    }
}
#endif
/**
 * @brief       PWM 0 Capture the callback function
 * @param       void *context
 * @retval      uint8_t 0
 */
__RAM_CODE uint8_t pwm_capture_ch0_callback(void *context)
{
    rf_pwm_recv_data();
    return 0;
}

/**
 * @brief       PWM 1 Capture the callback function
 * @param       void *context
 * @retval      uint8_t 0
 */
__RAM_CODE uint8_t pwm_capture_ch1_callback(void *context)
{
    rf_pwm_recv_data();
    return 0;
}

/**
 * @brief       PWM 2 Capture the callback function
 * @param       void *context
 * @retval      uint8_t 0
 */
__RAM_CODE uint8_t pwm_capture_ch2_callback(void *context)
{
    rf_pwm_recv_data();
    return 0;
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

void rf_set_agc_map(uint8_t agc_gain_1th, uint8_t agc_setp)
{
    uint8_t agc_map[5] = {0};
    for (uint8_t i = 0; i < sizeof(agc_map); i++) {
        agc_map[i] = agc_gain_1th - i * agc_setp;
    }

    XC_RF_2_4G->PGA_SETTING  = agc_map[0] | (agc_map[1] << 8) | (agc_map[2] << 16) | (agc_map[3] << 24);
    XC_RF_2_4G->TX_ADDR_H   &= ~(0xFF << 8);
    XC_RF_2_4G->TX_ADDR_H   |= (agc_map[4] << 8);
}
