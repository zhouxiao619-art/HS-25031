/*!J
 * \file      rf_2_4g.c
 *
 * \brief     Target RF 2.4g implementation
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
#include "xc6xxx_rf_2_4g.h"
#include "xc6xxx.h"
#if RF_MOUSE
#include "rf_mouse.h"
#endif
#ifdef RF_ADV_INTER
#include "rf_adv_config.h"
#endif
/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/
 
 #define RF_DEBUG(...)			

#define AD_RCCAL_FINISH_VAL 0x8000
#define RX_ON               0x01

#define PIPE0_LEN           XINCX_2_4G_PIPE0_LEN
#define PIPE1_LEN           XINCX_2_4G_PIPE1_LEN
#define PIPE2_LEN           XINCX_2_4G_PIPE2_LEN
#define PIPE3_LEN           XINCX_2_4G_PIPE3_LEN
#define PIPE4_LEN           XINCX_2_4G_PIPE4_LEN
#define PIPE5_LEN           XINCX_2_4G_PIPE5_LEN

#define TX_ADDR_L_VAL       XINCX_2_4G_ADDR_L
#define TX_ADDR_H_VAL       XINCX_2_4G_ADDR_H
#define RX_ADDR_L_VAL       TX_ADDR_L_VAL
#define RX_ADDR_H_VAL       TX_ADDR_H_VAL

#ifdef RF_ADV_INTER
extern uint8_t recv_adv_buf[XINCX_ADV_PIPE0_LEN];
#endif


/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
void nop_cnt(uint32_t cnt)
{
    for (uint32_t i = 0; i < cnt; i++)
        __nop();
}

/**
 * @brief       Set rf cmd
 * @param       uint8_t - cmd
 * @retval      void
 */
void rf_wr_cmd(uint8_t cmd)
{
    switch (cmd) {
        case R_RX_PLOAD:
            XC_RF_2_4G->CMD_CFG = cmd;
            break;

        default:
            XC_RF_2_4G->CMD_CFG = cmd;
            XC_RF_2_4G->CMD_CFG = CMD_DONE | cmd;
            break;
    }
}

/**
 * @brief       RF rc calibration
 * @param       void
 * @retval      void
 */
void rf_rc_calib(void)
{
    static uint8_t calib_flag = false;
    uint8_t delay_cnt         = 20;
    if (calib_flag)
        return;

    uint16_t r_val         = 0;
    // RG_ RCCAL_ CTRL (Rccal output code value control) def"101"
    XC_BT_RF->rccal_reg_l &= ~(0x7 << 8);
    XC_BT_RF->rccal_reg_l |= (0x5 << 8);
    delay_us(delay_cnt);
    // RG_RCCAL_RESETN = 1
    XC_BT_RF->rccal_reg_l |= (0x1 << 5);
    delay_us(delay_cnt);
    // RG_RCCAL_SEL = 0
    XC_BT_RF->rccal_reg_l &= ~(0x1 << 3);
    delay_us(delay_cnt);
    // RG_RCCAL_EN = 1
    XC_BT_RF->rccal_reg_l |= (0x1 << 2);
    delay_us(delay_cnt);
    // RG_RCCAL_START = 1
    XC_BT_RF->rccal_reg_l |= (0x1 << 4);
    delay_us(delay_cnt);
    r_val = XC_BT_RF->rccal_rslt_l;
    // Waiting for AD_ RCCAL_ FINISH raises the calibration value AD_ RCCAL_
    // CTRIM
    while (!(r_val & AD_RCCAL_FINISH_VAL)) {
        r_val = XC_BT_RF->rccal_rslt_l;
    }
    r_val                  = (XC_BT_RF->rccal_rslt_l & 0x7FFF) >> 10;
    // RG_RCCAL_SEL = 1
    XC_BT_RF->rccal_reg_l |= (0x1 << 3);
    // RG_RCCAL_EN = 0
    XC_BT_RF->rccal_reg_l &= ~(0x1 << 2);
    // RG_RCCAL_START = 0
    XC_BT_RF->rccal_reg_l &= ~(0x1 << 4);
    XC_BT_RF->rccal_reg_l &= ~(0x1F << 11);
    XC_BT_RF->rccal_reg_l |= r_val << 11;
    calib_flag             = true;
}

/**
 * @brief       Reset rf 2.4g modem
 * @param       void
 * @retval      void
 */
void reset_rf2_4g(void)
{
    uint32_t value = 0;
    value          = cpr_rf_reg1_get();
    cpr_rf_reg1_set(value & ~(1 << 21));
    delay_ms(2);
    cpr_rf_reg1_set(value | (1 << 21));
    delay_ms(1);
}

/**
 * @brief       Frequency offset tune
 * @param       uint8_t - val
 * @retval      void
 */
void freq_ctune(uint8_t val)
{
    if (val > 0x3f)
        return;
    uint32_t value = 0;
    value          = cprao_aon_rf_aonreg_get();
    cprao_aon_rf_aonreg_set((value & (~(0x3f << 20))) | ((val & 0x3f) << 20));
}

/**
 * @brief       Rf modem init
 * @param       void
 * @retval      void
 */
void rf24g_modem_init(void)
{
    // open bt clock
    /* BT_CLK clock control register */
    cpr_bt_clk_ctl__bt_clk_en__setf(ENABLE);

    /* BT_ MODEM_ CLK clock control register */
    cpr_bt_modem_clk_ctl__bt_modem_clk_en__setf(ENABLE);

    /* Configure BT_ PCLK_ EN enable */
    cpr_ctlapbclken_grctl__bt_pclk_en__setf(ENABLE);
    // CPR_AO BB_CORELDORF_EN
    cprao_aon_coreldo_en_set(ENABLE);

    /* detrefbias */
    XC_BT_RF->ana18_reg_l &= ~((0x7 << 3) | (0x7));
    XC_BT_RF->ana18_reg_l |= (0x1 << 3);
}

/**
 * @brief       Config 2.4g rf parameters
 * @param       void
 * @retval      void
 */
void rf24g_config(void)
{
    // Set sel_24G_rfchan, sel_24G_rfldoen, sel_24G_rampout regs to use 2.4G signal
    XC_BT_RF->BT.rx_ctrl_sel_l |= 0xE000;

#if (XINCX_RF_TRANS_RATE == DR_1M)
    XC_BT_RF->ana21_reg_l = (XC_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x3000;
#elif (XINCX_RF_TRANS_RATE == DR_2M)
    XC_BT_RF->ana21_reg_l  = (XC_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x2000;
    XC_BT_RF->ana3_reg_l  |= 0x01;
#else
    XC_BT_RF->ana21_reg_l = (XC_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x6000;
#endif
    // Manual afc
    XC_BT_RF->ana29_reg_l |= 0x02;
    // Afc pulse
    XC_BT_RF->ana28_reg_l |= 0x01;

    reset_rf2_4g();
    // enable 2.4G_mclk 2.4G_hclk  2div of 32MHz
#if (USE_64M_CRYSTAL)
    cpr_rf_reg1__rf24g_mclk_div__setf(3);
    cpr_bt_clk_ctl__bt_clk_div__setf(3);
    *BLE_COMN_CTRL &= ~0x30;
#else
    cpr_rf_reg1__rf24g_mclk_div__setf(1);
#endif
    cpr_rf_reg1__rf24g_hclk_en__setf(ENABLE);
    cpr_rf_reg1__rf24g_mclk_en__setf(ENABLE);
    // set 2.4G agc and iq from 2.4 modem
    cpr_rf_reg0__sel__24g_agc__setf(ENABLE);
    cpr_rf_reg0__sel__24g_hwpin__setf(ENABLE);

    *BLE_COMN_RF24G_CTRL    |= 0x700;

    XC_BT_RF->BT.rf_ctrl1_l |= (1 << 13);
    XC_BT_RF->BT.rf_ctrl1_l &= ~(1 << 12);
#ifdef XC62XX
    XC_BT_RF->ana2_reg_l &= ~(0x7 << 13);
		// Set the modulation parameters.
#ifdef XC62XX_RF_PAR
    XC_BT_RF->ana2_reg_l |= (0x6 << 13);
#else
    XC_BT_RF->ana2_reg_l |= (0x7 << 13);
#endif

    XC_BT_RF->ana2_reg_l &= ~(0xf << 5);
    XC_BT_RF->ana2_reg_l |= (0x6 << 5);
#else

#if (USE_64M_CRYSTAL)
    XC_BT_RF->ana2_reg_l &= ~(0x7 << 13);
    XC_BT_RF->ana2_reg_l |= (0x1 << 13);

    XC_BT_RF->ana2_reg_l &= ~(0xf << 5);
    XC_BT_RF->ana2_reg_l |= (0x2 << 5);
#else
    XC_BT_RF->ana2_reg_l &= ~((0xf << 5) | (0x7 << 13));
    XC_BT_RF->ana2_reg_l |= (0x6 << 5) | (0x6 << 13);
#endif
#endif
}

/**
 * @brief       Set rf dynpd
 * @param       uint8_t - dynpd
 * @retval      void
 */
void set_rf_dynpd(uint8_t dynpd) { XC_RF_2_4G->DYNPD = dynpd; }

/**
 * @brief       Set rf tx power
 * @param       uint8_t - tx_pwr
 * @retval      void
 */
void set_rf_power(uint8_t tx_pwr)
{

    XC_BT_RF->ana21_reg_l  = (XC_BT_RF->ana21_reg_l & (~0xfc0)) | ((tx_pwr & 0x3f) << 6);
    XC_RF_2_4G->RF_CH     &= ~(0x3f << 16);
    XC_RF_2_4G->RF_CH     |= (tx_pwr << 16);
}

/**
 * @brief       Set rf afc
 * @param       void
 * @retval      void
 */
void set_rf_afc(void)
{
    nop_cnt(4);
    XC_BT_RF->ana28_reg_l &= (~0x1); // Afc pulse
    nop_cnt(4);
    XC_BT_RF->ana28_reg_l |= 0x1; // Afc pulse
    nop_cnt(4);
}

/**
 * @brief       Set rf channel
 * @param       uint16_t - channel
 * @retval      void
 */
void set_rf_channel(uint16_t channel)
{
    XC_RF_2_4G->RF_CH &= ~(0x3fff);
#ifdef XC62XX
    if ((channel % 32) == 0) {
        /* 32的整数倍 */
        rf_clk_div23_en_soft_on();
        rf_chan_mult_1p5_soft_on();
        freq_ctune(0x0d);
        rf_chan_frac_offset(0xc000);
        channel -= 1;

    } else if ((channel % 16) == 0) {
        /* 16的整数倍 */
        rf_clk_div23_en_soft_on();
        rf_chan_mult_1p5_soft_on();
        freq_ctune(XINCX_2_4G_CRY_CPT_ARRAY);
        rf_chan_frac_offset(0x00);

    } else {
        /* 其他频点 */
        rf_chan_mult_1p5_soft_off();
        rf_clk_div23_en_soft_off();
        freq_ctune(XINCX_2_4G_CRY_CPT_ARRAY);
        rf_chan_frac_offset(0x00);
    }
#endif
#if (XINCX_RF_TRANS_RATE == DR_2M)
    XC_RF_2_4G->RF_CH |= ((XC_RF_2_4G->CFG_TOP & RX_ON) ? (channel - 2) : channel);
#else
    XC_RF_2_4G->RF_CH |= ((XC_RF_2_4G->CFG_TOP & RX_ON) ? (channel - 1) : channel);
#endif // XINCX_RF_TRANS_RATE
}

/**
 * @brief       Set rf tx addr
 * @param       uint32_t - addr_l
 *              uint32_t - addr_h
 * @retval      void
 */
void set_rf_txaddr(uint32_t addr_l, uint32_t addr_h)
{
    XC_RF_2_4G->TX_ADDR_L = addr_l;
    XC_RF_2_4G->TX_ADDR_H = (XC_RF_2_4G->TX_ADDR_H & 0xFF00) | (addr_h & 0xFF);
}

/**
 * @brief       Set rf pipe0 tx addr
 * @param       uint32_t - addr_l
 *              uint32_t - addr_h
 * @retval      void
 */
void set_rf_pipe0_rxaddr(uint32_t addr_l, uint32_t addr_h)
{
    XC_RF_2_4G->RX_ADDR_P0_L = addr_l;
    XC_RF_2_4G->RX_ADDR_P0_H = addr_h & 0xff;
}

/**
 * @brief       Set rf tx addr width
 * @param       uint8_t - bytes
 *
 * @retval      void
 */
void set_rf_tx_addr_width(uint8_t bytes)
{
    XC_RF_2_4G->SETUP_AW &= ~0xff;
    switch (bytes) {
        case 3:
            XC_RF_2_4G->SETUP_AW |= 0xa5;
            break;

        case 4:
            XC_RF_2_4G->SETUP_AW |= 0xaa;
            break;

        case 5:
            XC_RF_2_4G->SETUP_AW |= 0xaf;
            break;
    }
}

/**
 * @brief       Set rf data rate
 * @param       uint8_t - rate
 *
 * @retval      void
 */
void set_rf_DR(uint8_t rate) { XC_RF_2_4G->SETUP_RF = rate; }

/**
 * @brief       Set rf feature
 * @param       uint8_t - long_pld
 *              uint8_t - fec
 *              uint8_t - whiten
 *              uint8_t - dpl
 *              uint8_t - ack_pay
 *              uint8_t - dyn_ack
 * @retval      void
 */
void set_rf_feature(uint8_t long_pld, uint8_t fec, uint8_t whiten, uint8_t dpl, uint8_t ack_pay, uint8_t dyn_ack)
{
    XC_RF_2_4G->FEATURE = (long_pld << 5) | (fec << 4) | (whiten << 3) | (dpl << 2) | (ack_pay << 1) | dyn_ack;
}

/**
 * @brief       Set rf compatility feature
 * @param       uint8_t - guard_cfg
 *              uint8_t - long_pld_type
 *              uint8_t - preamble_num
 *              uint8_t - preamble_type
 *              uint8_t - crc_scope_header
 *              uint8_t - crc_scope_addr
 * @retval      void
 */
void set_rf_compatility_featue(uint8_t guard_cfg, uint8_t long_pld_type, uint8_t preamble_num, uint8_t preamble_type,
                               uint8_t crc_scope_header, uint8_t crc_scope_addr)
{
    XC_RF_2_4G->FEATURE = (XC_RF_2_4G->FEATURE & ~(0xff << 8)) | (guard_cfg << 15) | (long_pld_type << 14) |
                          (preamble_num << 12) | (preamble_type << 11) | (crc_scope_header << 9) |
                          (crc_scope_addr << 8);
}

/**
 * @brief       Set rf preamble
 * @param       uint8_t - preamble_word
 *
 * @retval      void
 */
uint8_t set_rf_preamble(uint32_t preamble_word)
{
    if (!(XC_RF_2_4G->FEATURE & ~(1 << 11)))
        return 1;
    XC_RF_2_4G->PREAMBLE = preamble_word;
    return 0;
}

/**
 * @brief       Set rf guard woard
 * @param       uint8_t - guard_word
 *
 * @retval      void
 */
void set_rf_guard_woard(uint16_t guard_word) { XC_RF_2_4G->GUARD = guard_word; }

/**
 * @brief       Set rf mode
 * @param       uint8_t - mode
 *
 * @retval      void
 */
void set_rf_mode(uint8_t mode)
{
#if (XINCX_RF_TRANS_RATE == DR_2M)
    XC_RF_2_4G->CFG_TOP = (XC_RF_2_4G->CFG_TOP & (~0x1ffff3)) | (mode & 0x01) | 0x1b8672;
#else
    XC_RF_2_4G->CFG_TOP = (XC_RF_2_4G->CFG_TOP & (~0x1ffff3)) | (mode & 0x01) | 0x0b8272;
#endif
}

/**
 * @brief       Set rf crc
 * @param       uint8_t - crc_bit
 * @retval      void
 */
void set_rf_crc(uint8_t crc_byte)
{
    uint32_t val = 0x0c;
    switch (crc_byte) {
        case CRC_0BYTE:
            val                  = 0x0c;
            XC_RF_2_4G->CFG_TOP &= ~val;
            break;

        case CRC_1BYTE:
            XC_RF_2_4G->CFG_TOP |= ~val;
            XC_RF_2_4G->CFG_TOP |= 0x08;
            break;

        case CRC_2BYTE:
            XC_RF_2_4G->CFG_TOP |= val;
            break;

        default:
            RF_DEBUG("The parameter is incorrect\n");
            break;
    }
}
#ifdef XC62XX
/**
 * @brief       Set rf pipe rx payload len
 * @param       uint8_t - p0_len
 *              uint8_t - p1_len
 *              uint8_t - p2_len
 *              uint8_t - p3_len
 *              uint8_t - p4_len
 *              uint8_t - p5_len
 * @retval      void
 */
void set_rf_pipe_rx_payLen(uint16_t p0_len, uint16_t p1_len, uint16_t p2_len, uint16_t p3_len, uint16_t p4_len,
                           uint16_t p5_len)
{
    uint8_t rx_pw_px_h = ((p0_len >> 8) << 0) | ((p1_len >> 8) << 1) | ((p2_len >> 8) << 2) | ((p3_len >> 8) << 3) |
                         ((p4_len >> 8) << 4) | ((p5_len >> 8) << 5);

    XC_RF_2_4G->RX_PW_Px_L =
        (p0_len & 0xff) | ((p1_len & 0xff) << 8) | ((p2_len & 0xff) << 16) | ((p3_len & 0xff) << 24);
    XC_RF_2_4G->RX_PW_Px_H = (p4_len & 0xff) | ((p5_len & 0xff) << 8) | ((rx_pw_px_h & 0x3f) << 16);
}

#else
/**
 * @brief       Set rf pipe rx payload len
 * @param       uint8_t - p0_len
 *              uint8_t - p1_len
 *              uint8_t - p2_len
 *              uint8_t - p3_len
 *              uint8_t - p4_len
 *              uint8_t - p5_len
 * @retval      void
 */
void set_rf_pipe_rx_payLen(uint8_t p0_len, uint8_t p1_len, uint8_t p2_len, uint8_t p3_len, uint8_t p4_len,
                           uint8_t p5_len)
{
    XC_RF_2_4G->RX_PW_Px_L = p0_len | (p1_len << 8) | (p2_len << 16) | (p3_len << 24);
    XC_RF_2_4G->RX_PW_Px_H = p4_len | (p5_len << 8);
}

#endif
/**
 * @brief       Set rf retry parameters
 * @param       uint8_t - cnt
 *              uint8_t - delay
 * @retval      void
 */
void set_rf_retr(uint8_t cnt, uint8_t delay) { XC_RF_2_4G->SETUP_RETR = cnt | (delay << 4); }

/**
 * @brief       Set rf pipe en_aa
 * @param       uint8_t - pipe0_enaa
 *              uint8_t - pipe1_enaa
 *              uint8_t - pipe2_enaa
 *              uint8_t - pipe3_enaa
 *              uint8_t - pipe4_enaa
 *              uint8_t - pipe5_enaa
 * @retval      void
 */
void set_rf_enaa(uint8_t pipe0_enaa, uint8_t pipe1_enaa, uint8_t pipe2_enaa, uint8_t pipe3_enaa, uint8_t pipe4_enaa,
                 uint8_t pipe5_enaa)
{

    XC_RF_2_4G->EN_AA = (pipe0_enaa << 0) | (pipe1_enaa << 1) | (pipe2_enaa << 2) | (pipe3_enaa << 3) |
                        (pipe4_enaa << 4) | (pipe5_enaa << 5);
    XC_RF_2_4G->EN_AA = pipe0_enaa;

    XC_RF_2_4G->EN_RXADDR == (pipe0_enaa << 0) | (pipe1_enaa << 1) | (pipe2_enaa << 2) | (pipe3_enaa << 3) |
        (pipe4_enaa << 4) | (pipe5_enaa << 5);
}

void set_rf_en_pipe(uint8_t user_pipe)
{
    XC_RF_2_4G->EN_AA = user_pipe;
#if (XINCX_RF_EMHAMCED_PACKET_MODE)
    XC_RF_2_4G->EN_RXADDR = user_pipe;
#else
    XC_RF_2_4G->EN_RXADDR = user_pipe | 0x1;
#endif
}

/**
 * @brief       Rf tx packet
 * @param       uint8_t * - data
 *              uint8_t - len
 * @retval      uint8_t - ret = 0 or 1
 */
__RAM_CODE uint8_t rf_tx_packet(uint8_t *data, uint16_t len)
{
    uint8_t ret;

    rf_wr_cmd(FLUSH_TX);
    XC_RF_2_4G->STATUS = MASK_TX_DS | MASK_MAX_RT;
    if ((XC_RF_2_4G->STATUS_FIFO & STAT_TX_EMPTY)) 
	{
        rf_wr_cmd(W_TX_PLOAD);
        for (uint8_t i = 0; i < len; i++)
            XC_RF_2_4G->TX_FIFO_DATA = data[i];
        CE_CTL_HIGH;
#ifdef XC_RF_ENHANCED
        /* txlo spi en,1=work,Ĭ��0 */
        XC_BT_RF->ana31_reg_l |= (1 << 5);
#endif                 // XC_RF_ENHANCED
        delay_us(50);
#ifdef XC_RF_ENHANCED
        /* txlo spi en,1=work,Ĭ��0 */
        XC_BT_RF->ana31_reg_l |= (1 << 4);
#else

        CE_CTL_LOW;
#endif // XC_RF_ENHANCED
        ret = false;
    }
	else
	{
        rf_wr_cmd(FLUSH_TX);
        ret = true;
    }
    return ret;
}

/**
 * @brief       Rf rx packet
 * @param       uint8_t * - buff
 *
 * @retval      uint8_t - len
 */
__RAM_CODE uint16_t rf_rx_packet(uint8_t *buff)
{
    uint16_t len = 0;

#ifdef XC62XX
	len = XC_RF_2_4G->RX_FIFO_LEN & 0x1ff;
#else
	len = XC_RF_2_4G->RX_FIFO_LEN & 0xff;
#endif
	if (len) {
		rf_wr_cmd(R_RX_PLOAD);

		for (uint8_t i = 0; i < len; i++) {
			buff[i] = XC_RF_2_4G->RX_FIFO_DATA;
		}
	}

	rf_wr_cmd(FLUSH_RX);
	XC_RF_2_4G->STATUS = MASK_RX_DR;
	
    return len;
}

/**
 * @brief       RF fill ack packet into FIFO
 * @param       uint8_t * - ack_buff
 * @param       uint8_t - buff_len
 * @retval      void
 */
void rf_fill_ack_packet(uint8_t *buff, uint8_t len)
{
	if(len)
	{
		rf_wr_cmd(W_ACK_PLOAD);

		for (uint8_t i = 0; i < len; i++) 
		{
			XC_RF_2_4G->TX_FIFO_DATA = buff[i];
		}
	}
}

uint8_t rf_read_ack_packet(uint8_t *buff)
{
	uint8_t ack_len;
	
	/* read ack payload len */
    rf_wr_cmd(R_RX_PL_WID);
    ack_len = XC_RF_2_4G->RX_FIFO_LEN & 0xff;
	
    if (ack_len) 
	{
		/* read ack payload */
        rf_wr_cmd(R_RX_PLOAD);
        for (uint32_t i = 0; i < ack_len; i++) 
		{
            buff[i] = XC_RF_2_4G->RX_FIFO_DATA;
        }
    }
	
	/* clear RX FIFO and flag */
    rf_wr_cmd(FLUSH_RX);
    XC_RF_2_4G->STATUS = MASK_RX_DR;

    return ack_len;
}

__RAM_CODE void rf_off_and_on(void)
{
	XC_RF_2_4G->CFG_TOP &= 0xfffffffd;
	XC_RF_2_4G->CFG_TOP |= 0x2;
}

/**
 * @brief       Rf set channel
 * @param       uint16_t - channel
 *
 * @retval      void
 */
void rf_set_channel(uint16_t channel)
{
    set_rf_channel(channel);
    set_rf_afc();
}

/**
 * @brief       Rf 2.4g Initialization
 * @param       void
 *
 * @retval      void
 */
void rf24g_init(void)
{
    /* Rf modem init*/
    rf24g_modem_init();

    /* Set up 2.4G RF modem*/
    rf24g_config();

    /* Set up crystal oscillator capacitor array */
    freq_ctune(XINCX_2_4G_CRY_CPT_ARRAY);

    /* Set up dynamic load */
    set_rf_dynpd(XINCX_2_4G_DYNPD);

    /* Set retransmission delay and retransmission frequency */
    set_rf_retr(XINCX_2_4G_RETRANS_CNT, XINCX_2_4G_RETRANS_DELAY);
    /* Set address width */
    set_rf_tx_addr_width(XINCX_RF_TX_ADDR_WIDTH);
    /* Set PTX address */
    set_rf_txaddr(TX_ADDR_L_VAL, TX_ADDR_H_VAL);
    /* Set PRX address */
    set_rf_pipe0_rxaddr(RX_ADDR_L_VAL, RX_ADDR_H_VAL);
    /* Set transfer rate */
    set_rf_DR(XINCX_RF_TRANS_RATE);
    /* Set CRC */
    set_rf_crc(XINCX_2_4G_CRC_BYTE);
    /* Set data frame format */
    set_rf_feature(XINCX_2_4G_LONG_PLD, XINCX_2_4G_FEC, XINCX_2_4G_WHITEN, XINCX_2_4G_DPL, XINCX_2_4G_ACK_PAY,
                   XINCX_2_4G_DYN_ACK);
    set_rf_compatility_featue(XINCX_2_4G_GUARD_CFG, XINCX_2_4G_LONG_PLD_TYPE, XINCX_2_4G_PREAMBLE_NUM,
                              XINCX_2_4G_PREAMBLE_TYPE, XINCX_2_4G_CRC_SCOPE_HEADER, XINCX_2_4G_CRC_SCOPE_ADDR);
    /* Set the leading code */
    set_rf_preamble(XINCX_2_4G_PREAMBLE);
    /* Set guard field */
    set_rf_guard_woard(XINCX_2_4G_GUARD);
    /* Set Payload */
    set_rf_pipe_rx_payLen(PIPE0_LEN, PIPE1_LEN, PIPE2_LEN, PIPE3_LEN, PIPE4_LEN, PIPE5_LEN);
    /* Set mode */
    set_rf_mode(XINCX_RF_MODE);
    /* Set transmission power */
    set_rf_power(XINCX_POWER);
    /* Set ack pipe*/
    set_rf_en_pipe(XINCX_RF_PIPE_ENABLE);
    /* pllldovout set 101. */
    rf_ana24_set();
#ifdef XC_RF_ENHANCED
    XC_BT_RF->ana1_reg_l &= ~(1 << 1);
#endif

#if (USE_64M_CRYSTAL)
    XC_RF_2_4G->TXPROC_CFG &= ~(0x1ff);
    XC_RF_2_4G->TXPROC_CFG |= 0x63; // 249k
    freq_ctune(0x25);               // ƫ1K
    writel(0x53021008, 0x609f);     // rf_ana2
    writel(0x53021018, 0x4118);     // rf_ana6
    writel(0x53021020, 0xece4);     // rf_ana8
#else
    /* RC filtering calibration */
    rf_rc_calib();
#endif
	/* pll i bias */
	XC_BT_RF->ana17_reg_l &=~0xffff;
	XC_BT_RF->ana17_reg_l |=0xeefe;
}


/**
 * @brief       Rf 2.4g rx handler
 * @param       void
 *
 * @retval      void
 */
__RAM_CODE void RF24G_Handler(void)
{
    rf_24g_callback(NULL);
    /* The stable time of receiving dynamic ACK is interrupted  */
    nop_cnt(4);
}

__WEAK void rf_24g_rx_dr_cb(void)
{

}

__WEAK void rf_24g_tx_ds_cb(void)
{
	
}

__WEAK void rf_24g_max_rt_cb(void)
{
	
}

__WEAK __RAM_CODE void rf_24g_callback(void *context)
{
    uint16_t rf_stat = XC_RF_2_4G->STATUS;
#ifdef XC62XX
    if (rf_stat & MASK_RX_SYNC) {
        // XC_RF_2_4G->STATUS |= MASK_RX_SYNC;
        // printf("-----------------------------1\n");
    }

    if (rf_stat & MASK_PBT_CRC_FAIL) {
        XC_RF_2_4G->STATUS |= MASK_PBT_CRC_FAIL;
    }

#endif

    /* Reception is interrupted when it completes */
    if (rf_stat & MASK_RX_DR) {
		rf_24g_rx_dr_cb();
        XC_RF_2_4G->STATUS = 
			MASK_RX_DR
#ifdef XC62XX
			| MASK_RX_SYNC
#endif
			;
    }

    /* The sending is interrupted when it completes */
    if (rf_stat & MASK_TX_DS) {
		rf_24g_tx_ds_cb();
        XC_RF_2_4G->STATUS = MASK_TX_DS;
    }

    /* The launch timeout is interrupted */
    if (rf_stat & MASK_MAX_RT) {
        rf_24g_max_rt_cb();
        XC_RF_2_4G->STATUS = MASK_MAX_RT;
    }
}

/**
 * @brief       rf_2M_config
 * @param       void
 * @return      void
 */
void rf_2M_config(void)
{
    XC_BT_RF->BT.rf_ctrl1_l |= (1 << 12) | (1 << 13);
    /* 2M Frequency select */
    XC_RF_2_4G->CFG_TOP      = (XC_RF_2_4G->CFG_TOP & 0xFFFFFFFF) | (1 << 10) | (1 << 20);
    XC_RF_2_4G->TXPROC_CFG   = ((XC_RF_2_4G->TXPROC_CFG & (~0x1FF)) | 0x158); // 0x158

    XC_BT_RF->ana5_reg_l    &= ~(0x1f);
    XC_BT_RF->ana5_reg_l    |= 0x06;

    XC_BT_RF->ana19_reg_l   &= ~((0x7 << 11) | (0xf << 4));
    XC_BT_RF->ana19_reg_l   |= (3 << 11);

    uint8_t agc_buff[5]      = {0};
    for (uint8_t i = 0; i < 5; i++) {
        agc_buff[i] = 0x42 - 10 * i;
        if (i == 4) {
            agc_buff[i] = agc_buff[i - 1] - 12;
        }
    }
    XC_RF_2_4G->PGA_SETTING  = (agc_buff[0] << 0) | (agc_buff[1] << 8) | (agc_buff[2] << 16) | (agc_buff[3] << 24);
    XC_RF_2_4G->TX_ADDR_H    = (XC_RF_2_4G->TX_ADDR_H & ~(0xff << 8)) | (agc_buff[4] << 8);

    XC_BT_RF->ana24_reg_l   &= ~(0x7);
    XC_BT_RF->ana24_reg_l   |= (0x2);

    XC_BT_RF->ana19_reg_l   &= ~(0xf);
    XC_BT_RF->ana19_reg_l   |= 0x4;

    XC_BT_RF->ana8_reg_l    &= ~(0x3 << 2);

    XC_BT_RF->ana11_reg_l   &= ~(0x1f << 6);
    XC_BT_RF->ana11_reg_l   |= (0x7 << 6);
}

void rf_ana24_set(void)
{
    /* Ana24<5:3>pllldovout, default 100 changed to 101 */
    XC_BT_RF->ana24_reg_l &= ~(0x7 << 3);
    XC_BT_RF->ana24_reg_l |= (0x5 << 3);
}

/**
 * @name        rf_rssi_init
 * @details     RSSI initialization
 * @param       void
 * @retval      void
 * @author      mahaitao
 * @date        2025-01-09
 */
void rf_rssi_init(void)
{
    uint8_t agc_map[5]       = {0x44, 0x3a, 0x30, 0x26, 0x1c};

    XC_RF_2_4G->RSSI         = 1 << 6;

    XC_RF_2_4G->AGC_SETTING &= ~(0xf << 16);
    XC_RF_2_4G->AGC_SETTING |= (2 << 16);

    XC_RF_2_4G->PGA_SETTING  = agc_map[0] | (agc_map[1] << 8) | (agc_map[2] << 16) | (agc_map[3] << 24);
    XC_RF_2_4G->TX_ADDR_H   &= ~(0xFF << 8);
    XC_RF_2_4G->TX_ADDR_H   |= (agc_map[4] << 8);
}

/**
 * @name        rf_get_rssi
 * @details     Obtain the RSSI value
 * @param       void
 * @retval      int16_t rssi_dbm
 * @author      mahaitao
 * @date        2025-01-09
 */
int16_t rf_get_rssi(void)
{
    int16_t rssi_dbm  = 0;
    int16_t esti_dbm  = (XC_RF_2_4G->RSSI >> 16) & 0xfff;
    uint16_t agc_gain = (XC_RF_2_4G->RSSI >> 8) & 0x7f;
    uint16_t agc      = ((agc_gain >> 4) + 1) * 6 + (agc_gain & 0xf) * 2;

    uint8_t loca_agc  = (XC_RF_2_4G->PGA_SETTING >> 24) & 0xff;

    if (loca_agc == agc) {
        rssi_dbm = ((esti_dbm * 100) / 16 - (87 + agc + 10) * 100) / 100;
    } else {
        rssi_dbm = ((esti_dbm * 100) / 16 - (87 + agc) * 100) / 100;
    }

    if (rssi_dbm <= (-93)) {
        rssi_dbm = rssi_dbm - (93 + rssi_dbm) / 2 - (93 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-90) && (rssi_dbm > (-93))) {
        rssi_dbm = rssi_dbm - (90 + rssi_dbm) / 2 - (90 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-85) && (rssi_dbm > (-90))) {
        rssi_dbm = rssi_dbm - (85 + rssi_dbm) / 2 - (85 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-80)) && (rssi_dbm > (-85))) {
        rssi_dbm = rssi_dbm - (80 + rssi_dbm) / 2 - (80 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-70)) && (rssi_dbm > (-80))) {
        rssi_dbm = rssi_dbm - (70 + rssi_dbm) / 2 - (70 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-60)) && (rssi_dbm > (-70))) {
        rssi_dbm = rssi_dbm - (60 + rssi_dbm) / 2 - (60 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-50)) && (rssi_dbm > (-60))) {
        rssi_dbm = rssi_dbm - (50 + rssi_dbm) / 2 - (50 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-40) && (rssi_dbm > (-50))) {
        rssi_dbm = rssi_dbm - (40 + rssi_dbm) / 2 - (40 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-30) && (rssi_dbm > (-40))) {
        rssi_dbm = rssi_dbm - (30 + rssi_dbm) / 2 - (30 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-20) && (rssi_dbm > (-30))) {
        rssi_dbm = rssi_dbm - (20 + rssi_dbm) / 2 - (20 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-10) && (rssi_dbm > (-20))) {
        rssi_dbm = rssi_dbm - (10 + rssi_dbm) / 2 - (10 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (0) && (rssi_dbm > (-10))) {
        rssi_dbm = rssi_dbm - (0 + rssi_dbm) / 2 - (0 + rssi_dbm) % 2;
    }
    return rssi_dbm;
}

#ifdef XC62XX
#if (PBT_INIT == 1)
void rf_pbt_init(void)
{
    /* FIFO 255 使能 */
    rf_set_fifo_len(1);
    /* 伪蓝牙使能 */
    rf_set_pbt_en();
    /* 伪蓝牙 header 字节数 */
    rf_set_pbt_h_len(1);
    /* 发送 header 配置 */
    rf_set_pbt_hl_offset(XINCX_2_4G_PBT_HL_OFFSET);

    /* length 发送顺序 */
    rf_set_pbt_hl_ord(0);
    /* payload 偏移bit 带符号位 */
    rf_set_pbt_pld_len_offset(0);

    /* 伪蓝牙 白化初始值  */
    rf_set_whiten_opt(1);
    rf_set_whiten_value(XINCX_2_4G_PBT_WHITEN_VALUE);

    /* 伪蓝牙CRC 初始值 */
    rf_set_pbt_crc_init(XINCX_2_4G_PBT_CRC_INIT_VALUE);

    XC_RF_2_4G->DYNPD = 0x00;
}
#endif
/**
 * @name        rf_set_pbt_hl_ord
 * @details     Configure the sending order of the pseudo Bluetooth length field
 * @param       bool - ord: 0-LSB 1-MSB
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_hl_ord(bool ord)
{
    XC_RF_2_4G->FEATURE &= ~(1 << 27);
    XC_RF_2_4G->FEATURE |= (ord << 27);

    uint8_t ret          = (XC_RF_2_4G->FEATURE >> 27) & 0x1;

    if (ret == ord) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_hl_offset
 * @details     The pseudo-Bluetooth Length field is offset in the header
 * @param       uint16_t - hl_offset: 0-The length field is not offset after the access code
 *                                    1-The length field is offset by 1-bit after the access code
 *                                    ...
 *                                    16-The length field is offset by 16-bit after the access code
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_hl_offset(uint16_t hl_offset)
{

    if (hl_offset > 16) {
        RF_DEBUG("The parameter is incorrect\n");
        return 1;
    }

    XC_RF_2_4G->FEATURE &= ~(0x1f << 22);
    XC_RF_2_4G->FEATURE |= (hl_offset << 22);

    uint8_t ret          = (XC_RF_2_4G->FEATURE >> 22) & 0x1f;

    if (ret == hl_offset) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_h_len
 * @details     The number of bytes in the pseudo-Bluetooth header field
 * @param       uint8_t - handler_len: 0- 1 byte
 *                                     1- 2 bytes
 *                                     2- 3 bytes
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_h_len(uint8_t handler_len)
{
    if (handler_len > 2) {
        RF_DEBUG("The parameter is incorrect\n");
        return 1;
    }

    XC_RF_2_4G->FEATURE &= ~(0x3 << 20);
    XC_RF_2_4G->FEATURE |= (handler_len << 20);

    uint8_t ret          = (XC_RF_2_4G->FEATURE >> 20) & 0x3;

    if (ret == handler_len) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_en
 * @details     Pseudo-Bluetooth enabled
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_en(void)
{
    XC_RF_2_4G->FEATURE |= (1 << 19);

    uint8_t ret          = (XC_RF_2_4G->FEATURE >> 19) & 1;

    if (ret == 1) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_off
 * @details     Pseudo Bluetooth off
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_off(void)
{
    XC_RF_2_4G->FEATURE &= ~(1 << 19);

    uint8_t ret          = (XC_RF_2_4G->FEATURE >> 19) & 0x1;

    if (ret == 0) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_crc_bit_inv
 * @details     CRC bit negation
 * @param       bool - crc_inv:0 - Do not reverse  1-Counter
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_crc_bit_inv(bool crc_inv)
{
    if (crc_inv) {
        XC_RF_2_4G->FEATURE |= (1 << 18);
    } else {
        XC_RF_2_4G->FEATURE &= ~(1 << 18);
    }

    uint8_t ret = (XC_RF_2_4G->FEATURE >> 18) & 0x1;

    if (ret == crc_inv) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_ack_type
 * @details     Pseudo Bluetooth off
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_ack_type(bool ack_type)
{
    if (ack_type) {
        XC_RF_2_4G->FEATURE |= (1 << 17);
    } else {
        XC_RF_2_4G->FEATURE &= ~(1 << 17);
    }

    uint8_t ret = (XC_RF_2_4G->FEATURE >> 17) & 0x1;

    if (ret == ack_type) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pid_det
 * @details     Whether or not to check for PID
 * @param       bool - pin_en :0-Not detected 1-detect
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pid_det(bool pin_en)
{
    if (pin_en) {
        XC_RF_2_4G->FEATURE |= (1 << 16);
    } else {
        XC_RF_2_4G->FEATURE &= ~(1 << 16);
    }

    uint8_t ret = (XC_RF_2_4G->FEATURE >> 16) & 0x1;

    if (ret == pin_en) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_fifo_len
 * @details     FIFO depth configuration
 * @param       bool - length_fifo:0-The depth is 128 bytes
 *                                 1-The depth is 256 bytes
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_fifo_len(bool length_fifo)
{
    if (length_fifo) {
        XC_RF_2_4G->FEATURE |= (1 << 10);
    } else {
        XC_RF_2_4G->FEATURE &= ~(1 << 10);
    }

    uint8_t ret = (XC_RF_2_4G->FEATURE >> 10) & 0x1;

    if (ret == length_fifo) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_get_pend_rxfrem_len
 * @details     Obtain the length of the data
 * @param       void
 * @retval      uint16_t len
 * @author      mahaitao
 * @date        2025-01-07
 */
uint16_t rf_get_pend_rxfrem_len(void)
{
    uint8_t fifo_len = (XC_RF_2_4G->FEATURE & 0x1) >> 10;
    if (fifo_len)
        return XC_RF_2_4G->RX_FIFO_LEN & 0x1ff;
    else
        return XC_RF_2_4G->RX_FIFO_LEN & 0xff;
}

/**
 * @name        rf_set_pbt_auto_trx
 * @details     Hardware automatic transceiver switching configuration
 * @param       bool - auto_trx: 0-disable 1-enable
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_auto_trx(bool auto_trx)
{
    if (auto_trx) {
        XC_RF_2_4G->PBT_CONFIG |= (1 << 29);
    } else {
        XC_RF_2_4G->PBT_CONFIG &= ~(1 << 29);
    }

    uint8_t ret = (XC_RF_2_4G->PBT_CONFIG >> 29) & 0x1;

    if (ret == auto_trx) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_pld_len_offset
 * @details     Pseudo Bluetooth Payload length offset, this value is a signed number, and the value range is
 * -16~+15
 * @param       uint8_t - offset : 0x10 deputies - 16
 *                                 0x00 stands for 0
 *                                 0x0F stands for +15
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_pld_len_offset(uint8_t offset)
{
    if (offset > 0x1f) {
        RF_DEBUG("The parameter is incorrect\n");
        return 1;
    }

    XC_RF_2_4G->PBT_CONFIG &= ~(0x1f << 20);
    XC_RF_2_4G->PBT_CONFIG |= (offset << 20);

    uint8_t ret             = (XC_RF_2_4G->PBT_CONFIG >> 20) & 0x1f;

    if (ret == offset) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_crc_init
 * @details     Pseudo Bluetooth CRC initial value configuration(24 bits)
 * @param       uint32_t init_val
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_init(uint32_t init_val)
{
    XC_RF_2_4G->PBT_CONFIG &= ~(0xffffff);
    XC_RF_2_4G->PBT_CONFIG |= (init_val & 0xffffff);

    uint8_t ret             = (XC_RF_2_4G->PBT_CONFIG >> 0) & 0xffffff;

    if (ret == init_val) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_config
 * @details     Pseudo-Bluetooth-related configurations
 * @param       uint8_t pbt_auto_trx
 *              int len_offset
 *              uint32_t pbt_crc_init
 * @retval      void
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_config(uint8_t pbt_auto_trx, int len_offset, uint32_t pbt_crc_init)
{
    rf_set_pbt_auto_trx(pbt_auto_trx);
    rf_set_pbt_pld_len_offset(len_offset);
    rf_set_pbt_crc_init(pbt_crc_init);
    return 0;
}

/**
 * @name        rf_get_pbt_timer
 * @details     Pseudo Bluetooth timer, starts counting when PBT_EN=1, and clears 0 when PBT_EN=0
 *              The counter accuracy depends on the SOC AHB clock frequency, e.g. 15.625ns when the clock frequency is
 * 64MHz
 * @param       void
 * @retval      timer
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_timer(void) { return XC_RF_2_4G->PBT_TIMER; }

/**
 * @name        rf_get_pbt_sync_timer
 * @details     The pseudo-Bluetooth RX receives the value of the Bluetooth timer at the time of the synchronization
 * word
 * @param       void
 * @retval      timer
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_sync_timer(void) { return XC_RF_2_4G->PBT_SYNC_TIME; }

/**
 * @name        rf_set_pbt_tx_head
 * @details     Pseudo-Bluetooth Tx Packet header configuration, LSB transmits first
 * @param       uint8_t *hadnler_buff
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_tx_head(uint8_t *hadnler_buff)
{
    uint8_t handler_len = (XC_RF_2_4G->FEATURE >> 20) & (0x3);
    switch (handler_len) {
        case 0:
            XC_RF_2_4G->PBT_TX_HEAD = hadnler_buff[0];
            break;
        case 1:
            XC_RF_2_4G->PBT_TX_HEAD = (hadnler_buff[0] << 8) | hadnler_buff[1];
            break;
        case 2:
            XC_RF_2_4G->PBT_TX_HEAD = (hadnler_buff[0] << 16) | (hadnler_buff[1] << 8) | (hadnler_buff[0]);
            break;

        default:
            break;
    }
    return 0;
}

/**
 * @name        rf_get_pbt_tx_head
 * @details     Gets the launch headler value
 * @param       void
 * @retval      PBT_TX_HEAD
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_tx_head(void) { return XC_RF_2_4G->PBT_TX_HEAD & 0xffffff; }

/**
 * @name        rf_get_pbt_rx_head
 * @details     Obtain the receiver headler value
 * @param       void
 * @retval      PBT_RX_HEAD
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_rx_head(void) { return XC_RF_2_4G->PBT_RX_HEAD & 0xffffff; }

/**
 * @name        rf_set_pbt_rx2tx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode RX to TX interval setting
 *              Accuracy: 62.5ns
 *              Time setting range: 0~255.9375us
 * @param       uint16_t timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_rx2tx_timer(uint16_t timer)
{
    XC_RF_2_4G->PBT_AUTO_TRX_TIME &= ~(0xfff << 12);
    XC_RF_2_4G->PBT_AUTO_TRX_TIME |= ((timer & 0xfff) << 12);

    uint8_t ret                    = (XC_RF_2_4G->PBT_CONFIG >> 12) & 0xfff;

    if (ret == timer) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_tx2rx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode TX to RX interval time setting
 *              Accuracy: 62.5ns
 *              Time setting range: 0~255.9375us
 * @param       uint16_t timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_tx2rx_timer(uint16_t timer)
{
    XC_RF_2_4G->PBT_AUTO_TRX_TIME &= ~(0xfff << 0);
    XC_RF_2_4G->PBT_AUTO_TRX_TIME |= ((timer & 0xfff) << 0);

    uint8_t ret                    = (XC_RF_2_4G->PBT_CONFIG >> 0) & 0xfff;

    if (ret == timer) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_auto_trx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode RX, TX interval time setting
 * @param       uint16_t pbt_rx2tx_timer
 *              uint16_t pbt_tx2rx_timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_auto_trx_timer(uint16_t pbt_rx2tx_timer, uint16_t pbt_tx2rx_timer)
{
    rf_set_pbt_rx2tx_timer(pbt_rx2tx_timer);
    rf_set_pbt_tx2rx_timer(pbt_tx2rx_timer);
    return 0;
}

/**
 * @name        rf_set_pbt_crc_fail_on
 * @details     reflect PBT_CRC_FAIL as active lowinterrupt on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_fail_on(void)
{
    XC_RF_2_4G->CFG_TOP |= (1UL << 31);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 31) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_crc_fail_off
 * @details     interrupt not reflected on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_fail_off(void)
{
    XC_RF_2_4G->CFG_TOP &= ~(1UL << 31);
    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 31) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_sync_inter_on
 * @details     reflect RX_SYNC as active lowinterrupt on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_sync_inter_on(void)
{
    XC_RF_2_4G->CFG_TOP |= (1 << 30);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 30) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_sync_inter_off
 * @details     interrupt not reflected on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_sync_inter_off(void)
{
    XC_RF_2_4G->CFG_TOP &= ~(1 << 30);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 30) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_whiten_value
 * @details     The whitening method of Panqi linear feedback shifts the initial value of the register
 *              Note: In pseudo-Bluetooth mode, this register is the initial value of pseudo-Bluetooth mode
 * whitening
 * @param       uint8_t - value
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_whiten_value(uint8_t value)
{
    XC_RF_2_4G->CFG_TOP &= ~(0x7f << 23);
    XC_RF_2_4G->CFG_TOP |= (value << 23);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 23) & 0x1;

    if (ret == value) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_panchip_whiten_on
 * @details     Adopt the whitening method of Panchip
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_panchip_whiten_on(void)
{
    XC_RF_2_4G->CFG_TOP |= (1 << 22);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 22) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_panchip_whiten_off
 * @details     The whitening option is controlled by bit[2] (WHITEN_OPT).
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_panchip_whiten_off(void)
{
    XC_RF_2_4G->CFG_TOP &= ~(1 << 22);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 22) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_whiten_opt
 * @details     Whiten option
 * @param       uint8_t whiten_opt :0-34B (ssv7241); 1-PN9 (CC2500)
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_whiten_opt(uint8_t whiten_opt)
{
    XC_RF_2_4G->CFG_TOP |= (1 << 12);

    uint8_t ret          = (XC_RF_2_4G->CFG_TOP >> 12) & 0x1;

    if (ret == whiten_opt) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pllon_lock_time
 * @details     PLL lock time configuration
 * @param       uint8_t pll_timer:0x0: 20us;
 *                                0x1: 27.5us;
 *                                ...
 *                                0xF: 132.5us
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pllon_lock_time(uint8_t pll_timer)
{
    if (pll_timer > 0xf) {
        RF_DEBUG("The parameter is incorrect\n");
        return 1;
    }

    XC_RF_2_4G->SETUP_AW &= ~(0xf << 4);
    XC_RF_2_4G->SETUP_AW |= (pll_timer << 4);

    uint8_t ret           = (XC_RF_2_4G->SETUP_AW >> 4) & 0xf;

    if (ret == pll_timer) {
        return 0;
    } else {
        return 1;
    }
}

uint8_t rf_clk_div23_en_soften_on(void)
{
    XC_BT_RF->BT.rf_ctrl1_l |= (1 << 11);
    return 0;
}

uint8_t rf_clk_div23_en_soften_off(void)
{
    XC_BT_RF->BT.rf_ctrl1_l &= ~(1 << 11);
    return 0;
}

uint8_t rf_clk_div23_en_soft_on(void)
{
    XC_BT_RF->BT.rf_ctrl1_l |= (1 << 10);
    return 0;
}

uint8_t rf_clk_div23_en_soft_off(void)
{
    XC_BT_RF->BT.rf_ctrl1_l &= ~(1 << 10);
    return 0;
}

uint8_t rf_chan_mult_1p5_soften_on(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) |= (1 << 19);
    return 0;
}

uint8_t rf_chan_mult_1p5_soften_off(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) &= ~(1 << 19);
    return 0;
}

uint8_t rf_chan_mult_1p5_soft_on(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) |= (1 << 18);
    return 0;
}

uint8_t rf_chan_mult_1p5_soft_off(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) &= ~(1 << 18);
    return 0;
}

uint8_t rf_chan_frac_offset(uint32_t value)
{
    if (value > 0x3ffff) {
        RF_DEBUG("The parameter is incorrect\n");
        return 1;
    }

    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) &= ~(0x3ffff);
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) |= value;
    return 0;
}

#endif

void rf_set_freq_dev(uint16_t freq_dev)
{
	XC_RF_2_4G->TXPROC_CFG &= ~(0x1ff);
	XC_RF_2_4G->TXPROC_CFG |= freq_dev;
}

uint16_t rf_get_freq_dev(void)
{
	return (XC_RF_2_4G->TXPROC_CFG & 0x1ff);
}

/**
 * @brief       RF ack payload config
 * @param       void
 * @retval      void
 */
void rf_ack_payload_config(void)
{
    XC_RF_2_4G->SETUP_RETR = 0xf0;
}

