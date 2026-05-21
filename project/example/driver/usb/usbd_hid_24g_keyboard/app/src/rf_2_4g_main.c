/*!
 * \file      main.c
 *
 * \brief     Target main implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \code
 *
 *            _  __ _       ________    _
 *           | |/ /(_)___  / ____/ /_  (_)___
 *           |   // / __ \/ /   / __ \/ / __ \
 *          /   |/ / / / / /___/ / / / / /_/ /
 *         /_/|_/_/_/ /_/\____/_/ /_/_/ .___/
 *                                   /_/
 *           (C) 2022-2025 XinChip
 *
 * \endcode
 *
 * \author     ( XinChip ) Alex-J
 *
 * \author     ( XinChip )
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "rf_2_4g_main.h"

/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
bool rf_tx_timer_flag = false;
bool rf_trx_tx_flag   = false;

uint32_t rx_cnt       = 0;
uint32_t tx_cnt       = 0;
uint8_t tx_buff[256]  = {0};
uint8_t rx_buff[256]  = {0};

uint8_t tx_stat;

extern bool rf24g_tx_irq_flag;
extern bool rf24g_rx_irq_flag;
extern uint32_t recv_len;
extern uint8_t recv_buf[];
/*------------------------------------------------------------------------------------
                                     Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void timer_init(uint8_t timer_id, uint32_t timer_cnt)
{
    LOGI("timer_init\r\n");

    uint32_t timerx_us = timer_cnt * 1000;
    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32M_DIV;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_1MHzOr1K;
    timer_cfg.timer_mode    = TIMER_MODE_CYCLE;

    xc_timer_init(timer_id, &timer_cfg);
    xc_timer_set_value(timer_id, timerx_us);
    xc_timer_start(timer_id);
}

/**
 * @brief       timer0_Callback
 * @param       void * - context
 *
 * @retval      void
 */
void timer0_callback(void *context)
{
#if (XINCX_RF_MODE == TX_MODE)
    rf_tx_timer_flag = true;
#elif (XINCX_RF_MODE == TRX_MODE)
    rf_trx_tx_flag = true;
#endif //(XINCX_RF_MODE)
}

#ifdef DEBUG_LOG
/**
 * @brief       RF 2.4g register information printing
 * @param       void
 * @retval      void
 */
void rf_2M_reg_info(void)
{
    /* Register information printing */
    LOGI("CFG_TOP:       0x%08x\r\n", XC_RF_2_4G->CFG_TOP);
    LOGI("TXPROC_CFG:    0x%08x\r\n", XC_RF_2_4G->TXPROC_CFG);
    LOGI("RXPROC_CFG_L:  0x%08x\r\n", XC_RF_2_4G->RXPROC_CFG_L);
    LOGI("RF_CH:         0x%08x\r\n", XC_RF_2_4G->RF_CH);
    LOGI("rccal_reg_l:   0x%08x\r\n", XC_BT_RF->rccal_reg_l);
    LOGI("ana2_reg_l:    0x%08x\r\n", XC_BT_RF->ana2_reg_l);
    LOGI("ana3_reg_l:    0x%08x\r\n", XC_BT_RF->ana3_reg_l);
    LOGI("ana4_reg_l:    0x%08x\r\n", XC_BT_RF->ana4_reg_l);
    LOGI("ana5_reg_l:    0x%08x\r\n", XC_BT_RF->ana5_reg_l);
    LOGI("ana14_reg_l:   0x%08x\r\n", XC_BT_RF->ana14_reg_l);
    LOGI("ana15_reg_l:   0x%08x\r\n", XC_BT_RF->ana15_reg_l);
    LOGI("ana16_reg_l:   0x%08x\r\n", XC_BT_RF->ana16_reg_l);
    LOGI("ana17_reg_l:   0x%08x\r\n", XC_BT_RF->ana17_reg_l);
    LOGI("ana18_reg_l:   0x%08x\r\n", XC_BT_RF->ana18_reg_l);
    LOGI("ana21_reg_l:   0x%08x\r\n", XC_BT_RF->ana21_reg_l);
    LOGI("AON_RF_AONREG: 0x%08x\r\n", cprao_aon_rf_aonreg_get()); // 0x36
}

/**
 * @brief       Rf 2.4g dump log
 * @param       void
 *
 * @retval      void
 */
void rf_dump_log(void)
{
    LOGI("***************** 2.4G Param ******************\n");
    LOGI("CFG_TOP:       0x%08x\r\n", XC_RF_2_4G->CFG_TOP);
    LOGI("EN_AA:         0x%08x\r\n", XC_RF_2_4G->EN_AA);
    LOGI("EN_RXADDR:     0x%08x\r\n", XC_RF_2_4G->EN_RXADDR);
    LOGI("SETUP_AW:	     0x%08x\r\n", XC_RF_2_4G->SETUP_AW);
    LOGI("SETUP_RETR:    0x%08x\r\n", XC_RF_2_4G->SETUP_RETR);
    LOGI("RF_CH:         0x%08x\r\n", XC_RF_2_4G->RF_CH);
    LOGI("SETUP_RF:      0x%08x\r\n", XC_RF_2_4G->SETUP_RF);
    LOGI("STATUS:        0x%08x\r\n", XC_RF_2_4G->STATUS);
    LOGI("OBSERVE_TX:    0x%08x\r\n", XC_RF_2_4G->OBSERVE_TX);
    LOGI("RSSI:          0x%08x\r\n", XC_RF_2_4G->RSSI);
    LOGI("RX_ADDR_P0:    0x%02x %08x\r\n", 0xFF & (XC_RF_2_4G->RX_ADDR_P0_H), XC_RF_2_4G->RX_ADDR_P0_L);
    LOGI("RX_ADDR_P1:    0x%02x %08x\r\n", 0xFF & (XC_RF_2_4G->RX_ADDR_P1_H), XC_RF_2_4G->RX_ADDR_P1_L);
    LOGI("RX_ADDR_P2TOP5:0x%08x\r\n", XC_RF_2_4G->RX_ADDR_P2TOP5);
    LOGI("BER_RESULT:	 0x%08x%08x\r\n", XC_RF_2_4G->BER_ERR_CNT, XC_RF_2_4G->BER_RECV_CNT);
    LOGI("AGC_SETTING:   0x%08x\r\n", XC_RF_2_4G->AGC_SETTING);
    LOGI("PGA_SETTING:   0x%02x %08x\r\n", ((XC_RF_2_4G->TX_ADDR_H) & 0xFF00) >> 8, XC_RF_2_4G->PGA_SETTING);
    LOGI("TX_ADDR:	     0x%02x %08x\r\n", ((XC_RF_2_4G->TX_ADDR_H) & 0xFF), XC_RF_2_4G->TX_ADDR_L);
    LOGI("RX_PW_PX:	     0x%04x %08x\r\n", 0xFFFF & (XC_RF_2_4G->RX_PW_Px_H), XC_RF_2_4G->RX_PW_Px_L);
    LOGI("STATUS_FIFO:   0x%08x\r\n", XC_RF_2_4G->STATUS_FIFO);
    LOGI("RSSIREC:	     0x%08x\r\n", XC_RF_2_4G->RSSIREC);
    LOGI("TXPROC_CFG:    0x%08x\r\n", XC_RF_2_4G->TXPROC_CFG);
    LOGI("RXPROC_CFG:    0x%02x %08x\r\n", 0xFF & (XC_RF_2_4G->RXPROC_CFG_H), XC_RF_2_4G->RXPROC_CFG_L);
    LOGI("DYNPD:  	     0x%08x\r\n", XC_RF_2_4G->DYNPD);
    LOGI("FEATURE:	     0x%08x\r\n", XC_RF_2_4G->FEATURE);
    LOGI("PGA_SETTING_H: 0x%08x\r\n", XC_RF_2_4G->TX_ADDR_H);
#ifdef XC62XX
    LOGI("HW_CONFIG:     0x%08x\r\n", XC_RF_2_4G->HW_CONFIG);
    LOGI("PBT_CONFIG:    0x%08x\r\n", XC_RF_2_4G->PBT_CONFIG);
    LOGI("PBT_TIMER:     0x%08x\r\n", XC_RF_2_4G->PBT_TIMER);
    LOGI("PBT_SYNC_TIME: 0x%08x\r\n", XC_RF_2_4G->PBT_SYNC_TIME);
    LOGI("PBT_TX_HEAD:   0x%08x\r\n", XC_RF_2_4G->PBT_TX_HEAD);
    LOGI("PBT_RX_HEAD:   0x%08x\r\n", XC_RF_2_4G->PBT_RX_HEAD);
    LOGI("PBT_AUTO_TRX_TIME: 0x%08x\r\n", XC_RF_2_4G->PBT_AUTO_TRX_TIME);
#endif
    LOGI("TX_POWER       0x%08x\r\n", (XC_BT_RF->ana21_reg_l >> 6) & 0x3f);
    LOGI("ana11_reg_l:   0x%08x\r\n", XC_BT_RF->ana11_reg_l);
    LOGI("***********************************************\n");
    LOGI("\r\n");
}
#endif // DEBUG_LOG
void GetPointerData(uint8_t *pbuf);


// 1,2,3,4,5,6,7,8,9,0
const uint8_t key_codes[] = {0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27};
uint8_t key_codes_id = 0;
/**
 * @brief       RF 2.4g data config
 * @param       uint8_t * - buff
 *              uint8    - len
 * @retval      uint8_t - 0
 */
uint8_t rf_data_config(uint8_t *buff, uint16_t len)
{
    if (len == 0) {
        return RF_FAIL;
    }

    buff[0] = key_codes[key_codes_id];
		key_codes_id = key_codes_id >=9 ? 0: key_codes_id+1;
    return RF_SUCCESS;
}



/**
 * @brief       RF 2.4g buff info
 * @param       uint8_t * - buff
 *              uint8_t len
 * @retval      void
 */
void rf_buff_info(uint8_t *buff, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
        LOGI("%02x ", buff[i]);
    LOGI("\r\n");
}

void rf_switch_mode(uint8_t mode, uint16_t channel)
{
    CE_CTL_LOW;
    uint8_t rf_mode = 0;
    switch (mode) {
        case TRX_MODE:
        case TX_MODE:
            break;
        case RX_MODE:
            rf_mode = 1;
            break;

        default:
            LOGI("The mode is set incorrectly\n");
            return;
    }
    set_rf_mode(mode);
    rf_set_channel(channel);
#ifdef XC62XX
    XC_RF_2_4G->STATUS = ((XC_RF_2_4G->CFG_TOP >> 30) & 0x3 << 7) | ((XC_RF_2_4G->CFG_TOP >> 4) & 0x7 << 4);
#else
    XC_RF_2_4G->STATUS = MASK_ALL_INTER;
#endif
    rf_wr_cmd(FLUSH_RX);
    rf_wr_cmd(FLUSH_TX);

    if (rf_mode) {
        CE_CTL_HIGH;
    }
}

void GetPointerData(uint8_t *pbuf)
{
    static int32_t move_cnt = 0;
    static uint8_t step_x_y = 0;
    static int8_t x = 0, y = 0;
    static uint16_t cursor_step = 2;
    static uint16_t cursor_width = 200;

    move_cnt++;
    if (move_cnt > cursor_width) {
        step_x_y++;
        step_x_y = step_x_y % 4;
        move_cnt = 0;
    }
    
    switch (step_x_y) {
        case 0: {
            y = 0;
            x = cursor_step;
        } break;

        case 1: {
            x = 0;
            y = cursor_step;
        } break;

        case 2: {
            y = 0;
            x = (int8_t)(-cursor_step);
        } break;

        case 3: {
            x = 0;
            y = (int8_t)(-cursor_step);
        } break;
    }

    pbuf[0] = 0;
    pbuf[1] = x;
    pbuf[2] = y;
    pbuf[3] = 0;
}

void rf_24g_tx_ds_cb(void)
{
	rf24g_tx_irq_flag = true;
}

extern uint8_t rf_2_4g_keyboard_data_ready;
extern bool rf_tx_1ms_transmit;
void rf_transmit(void)
{
#if (XINCX_RF_COMPATIBILITY_MODE == PANCHIP_PACKET)
#if (XINCX_RF_MODE == TX_MODE)
    if (rf24g_tx_irq_flag) {
        rf_data_config(tx_buff, XINCX_2_4G_PIPE0_LEN);
        rf_tx_normal_manage(tx_buff, XINCX_2_4G_PIPE0_LEN);
    }
#else
    rf_rx_normal_manage();
#endif
#else
#if ((!XINCX_RF_NVIC_MODE) && (XINCX_RF_MODE != TRX_MODE))
#if (XINCX_RF_MODE == TX_MODE)
    // 轮询发射
    rf_data_config(tx_buff, BUFF_LEN);
//    tx_buff[0] = tx_cnt;
    tx_stat    = rf_tx_event(tx_buff, BUFF_LEN);
#if (XINCX_RF_EMHAMCED_PACKET_MODE)
    if (tx_stat == TX_DATA_OK) {
        uint16_t ack_len = rf_rx_packet(rx_buff);
        LOGI("yes ack len:%d\n", ack_len);
        rx_cnt++;
        rf_buff_info(rx_buff, ack_len);
        rf_wr_cmd(FLUSH_RX);
    } else if (tx_stat == TX_RETRANS_MAX) {
        LOGI("no ack\n");
    }
    tx_cnt += 1;
    LOGI("tx_cnt:%d, rx_cnt:%d\n", tx_cnt, rx_cnt);
#else
    tx_cnt += 1;
    LOGI("tx_cnt:%d\n", tx_cnt);
#endif
    delay_ms(105);
#else

    // 轮询接收
    uint16_t len = rf_rx_event(rx_buff);

    /* Receiving end polling data processing */
    if (len != 0) {
				rf_2_4g_keyboard_data_ready = 1;
        /* Entering standby mode */
        CE_CTL_LOW;
        /* Receive Count */
        rx_cnt += 1;
        //        rf_buff_info(rx_buff, len);
        LOGI("rx_cnt:%d,len:%d\n", rx_cnt, len);
        /* Receive read data buffer reset */
//        memset(rx_buff, 0, len);
        len = 0;
        /* Entering the receiver */
        CE_CTL_HIGH;
    }
#endif
#elif (XINCX_RF_MODE != TRX_MODE)
    // 中断接收
    if (rf24g_rx_irq_flag) {
        rf24g_rx_irq_flag = false;
        CE_CTL_LOW;
        uint16_t len = recv_len;
        if (len) {
            memcpy(rx_buff, recv_buf, len);
            /* Receive Count */
            rx_cnt += 1;
            // rf_buff_info(rx_buff, len);
            LOGI("rx_cnt:%d,len:%d\n", rx_cnt, len);
						rf_2_4g_keyboard_data_ready = 1;
            /* Receive read data buffer reset */
//            memset(rx_buff, 0, len);
            memset(recv_buf, 0, len);
            len = 0;
        }
        // rf_wr_cmd(FLUSH_RX);
        /* Entering the receiver */
        CE_CTL_HIGH;
    }
    // 中断发射
    if (rf24g_tx_irq_flag) {
        rf24g_tx_irq_flag = false;
#if (XINCX_RF_EMHAMCED_PACKET_MODE)
        if (tx_stat == TX_DATA_OK) {
            uint16_t ack_len = rf_rx_packet(rx_buff);
            LOGI("yes ack len:%d\n", ack_len);
            rx_cnt++;
            rf_buff_info(rx_buff, ack_len);
            rf_wr_cmd(FLUSH_RX);
        } else if (tx_stat == TX_RETRANS_MAX) {
            LOGI("no ack\n");
        }
        tx_cnt += 1;
        LOGI("tx_cnt:%d, rx_cnt:%d\n", tx_cnt, rx_cnt);
#else
        tx_cnt += 1;
        LOGI("tx_cnt:%d\n", tx_cnt);
#endif
        tx_stat = TX_DATA_INVALID;
        rf_data_config(tx_buff, BUFF_LEN);
//        tx_buff[0] = tx_cnt;
        rf_tx_packet(tx_buff, BUFF_LEN);
        delay_ms(105);
    }

#endif //!(XINCX_RF_NVIC_MODE)

#if (XINCX_RF_MODE == TRX_MODE)
    if (rf_trx_tx_flag) {
        rf_trx_tx_flag  = false;
        tx_cnt         += 1;
        /* 切换发射模式 */
        rf_switch_mode(TX_MODE, XINCX_2_4G_CHANNEL);
        tx_buff[0] = tx_cnt;
        /* 开始发射等到发送完成中断 */
        rf_tx_packet(tx_buff, 32);
#if GPIO_TEST
        xc_gpio_write_pin(TEST_GPIO_2, GPIO_PIN_SET);
#endif
    }

    // 收发切换(中断触发)，含有接收超时配置
    if (rf24g_rx_irq_flag) {
        rf24g_rx_irq_flag = false;
        uint16_t len      = recv_len;
        CE_CTL_LOW;
        if (len) {
#if GPIO_TEST
            xc_gpio_write_pin(TEST_GPIO_1, GPIO_PIN_SET);
#endif
            memcpy(rx_buff, recv_buf, len);
            /* Receive Count */
            rx_cnt += 1;
            // rf_buff_info(rx_buff, len);
            //LOGI("rx_buff[0]:%02x,rx_cnt:%d, len:%d\n", rx_buff[0], rx_cnt, len);
            /* Receive read data buffer reset */
            memset(rx_buff, 0, len);
            len      = 0;
            recv_len = 0;
#if GPIO_TEST
            xc_gpio_write_pin(TEST_GPIO_1, GPIO_PIN_RESET);
#endif
        }
        CE_CTL_HIGH;
    }

    if (rf24g_tx_irq_flag) {
        rf24g_tx_irq_flag = false;
        //LOGI("tx_cnt:%d\n",tx_cnt);
#if GPIO_TEST
        xc_gpio_write_pin(TEST_GPIO_2, GPIO_PIN_RESET);
#endif
        /* 切换接收模式 */
        rf_switch_mode(RX_MODE, XINCX_2_4G_CHANNEL);
    }

#endif // XINCX_RF_MODE
#endif
}
