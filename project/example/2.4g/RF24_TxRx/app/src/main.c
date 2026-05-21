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
#include "main.h"

/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/
#define BUFF_LEN    32
#define TRX_TX_INTERVAL_MS    200000    // 2秒发送间隔

/* TRX状态机定义 */
typedef enum {
    TRX_STATE_IDLE = 0,       // 空闲状态
    TRX_STATE_TX_SENDING,      // 发送中
    TRX_STATE_TX_WAIT,         // 等待发送完成
    TRX_STATE_RX_MODE          // 接收模式
} trx_state_t;

/*------------------------------------------------------------------------------------
                                     Static Variables
 -------------------------------------------------------------------------------------*/
static uint32_t	rx_cnt      	= 0;
static uint32_t	tx_cnt      	= 0;
static uint8_t	tx_buff[256]	= {0};
static uint8_t	rx_buf[256]		= {0};
static uint16_t	rx_len			= 0;

static bool rf24g_rx_irq_flag = false;
static bool rf24g_tx_irq_flag = false;

/* TRX状态机变量 */
static trx_state_t trx_state = TRX_STATE_IDLE;
static uint32_t trx_timer_ms = 0;  // 定时器（毫秒）




/*------------------------------------------------------------------------------------
                                     Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

/**
 ****************************************************************************************
 * @brief      Clock Initialization
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */

 void clock_init(void)
 {
     CLOCK_InitCfg_t clock_cfg;
 
     clock_cfg.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
     clock_cfg.hfclk_in  = CLOCK_HFCLK_IN_32M;
 #if (RC_32K)
     clock_cb.lfclk_src = CLOCK_LFCLK_SRC_RC;
 #endif //(RC_32K)
 
 #if (XTAL_32K)
     clock_cb.lfclk_src = CLOCK_LFCLK_SRC_XTAL;
 #endif // (XTAL_32K)
 
 #if (XTAL_32768K)
     clock_cb.lfclk_src = CLOCK_LFCLK_SRC_XTAL;
 #endif // (XTAL_32768K)
 #ifdef XC62XX
     clock_cb.lfclk_src  = CLOCK_LFCLK_SRC_RC;
     clock_cfg.lfclk_in  = CLOCK_LFCLK_IN_32K;
 #else
     if (clock_cfg.lfclk_src == CLOCK_LFCLK_SRC_XTAL) {
         clock_cfg.lfclk_in = CLOCK_LFCLK_IN_32768;
     } else if (clock_cfg.lfclk_src == CLOCK_LFCLK_SRC_RC) {
         clock_cfg.lfclk_in = CLOCK_LFCLK_IN_32K;
     }
 #endif
     xc_clock_init_cfg(&clock_cfg);
 
     SysTick_Config(xc_clock_hfclk_in_get() / 100);
     SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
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

void app_uart_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;
    gpio_cfg.FunSel         = UART0_TX;

    gpio_cfg.Pin            = GPIO_18;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.FunSel = UART0_RX;
    gpio_cfg.Pin    = GPIO_19;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    xc_gpio_init(&gpio_cfg);

    UART_InitCfg_t uart_cfg      = {0};

    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_STOP_1_BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_115200;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

    xc_uart_init(UART0_IDX, &uart_cfg);
}

/* switch mode and set channel */
void rf_switch_mode(uint8_t mode, uint16_t channel)
{
    CE_CTL_LOW;

    switch (mode) {
        case TX_MODE:
        case RX_MODE:
            break;

        default:
            LOGI("The mode is set incorrectly\n");
            while(1);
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

    if (mode) {
        CE_CTL_HIGH;
    }
}


/* RF发送完成回调 */
void rf_24g_tx_ds_cb(void)
{
	/* set flag */
	rf24g_tx_irq_flag = true;
}

/* RF接收完成回调 */
void rf_24g_rx_dr_cb(void)
{
	/* stop RF */
	CE_CTL_LOW;
	
	/* set flag */
	rf24g_rx_irq_flag = true;
	
	/* recv data */
	rx_len = rf_rx_packet(rx_buf);
	
	/* start RF */
	CE_CTL_HIGH;
}


void rf24g_tx_demo()
{
    uint32_t i;

    /* Set the communication mode */
    rf_switch_mode( TX_MODE, XINCX_2_4G_CHANNEL);

    /* fill data */
    for(i=0;i<BUFF_LEN;i++)
    {
        tx_buff[i] = i;
    }
	
	LOGI("%s start!\n",__FUNCTION__);
	
    /* main loop */
    while(true)
    {
        tx_buff[0] = tx_cnt;
        rf_tx_packet(tx_buff, BUFF_LEN);
        LOGI("sent:%d\n", tx_cnt);
        tx_cnt ++;
        delay_ms(500);
    }
}

void rf24g_rx_demo()
{
	/* Set the communication mode */
	rf_switch_mode( RX_MODE, XINCX_2_4G_CHANNEL);
	
	LOGI("%s start!\n",__FUNCTION__);
	
	/* main loop */
	while(true)
	{
		if (rf24g_rx_irq_flag) 
		{
			rf24g_rx_irq_flag = false;
			if (rx_len) 
			{
				/* Receive Count */
				rx_cnt += 1;

				LOGI("\nrecvCnt=%d\npayload:", rx_cnt);
				rf_buff_info( rx_buf, rx_len);
			}
		}
	}

}

/**
 * @brief       RF24G TRX Simple Demo (非阻塞轮询方式)
 * @details     每2秒发送一次数据，然后切换到接收模式，循环执行
 *              使用状态机实现，非阻塞轮询，需要在主循环中频繁调用
 *              使用SysTick VAL寄存器计算时间（非阻塞）
 * @param       void
 * @retval      void
 */
void rf24g_trx_simple_demo()
{
    static bool initialized = false;
    static uint32_t last_tick = 0;
    static uint32_t call_count = 0;  // 调用计数器
    uint32_t i;
    uint32_t current_tick;
    uint32_t tick_diff;
    uint32_t reload_val = SysTick->LOAD + 1;  // SysTick重载值
    
    /* 初始化：填充测试数据 */
    if (!initialized)
    {
        for(i = 0; i < BUFF_LEN; i++)
        {
            tx_buff[i] = i;
        }
        trx_state = TRX_STATE_IDLE;
        trx_timer_ms = 0;
        last_tick = SysTick->VAL;
        call_count = 0;
        initialized = true;
        LOGI("%s start!\n", __FUNCTION__);
    }
    
    /* 使用SysTick计算经过的时间（非阻塞方式） */
    current_tick = SysTick->VAL;
    
    /* 计算tick差值（SysTick向下计数） */
    if (current_tick <= last_tick)
    {
        /* 正常递减 */
        tick_diff = last_tick - current_tick;
    }
    else
    {
        /* SysTick重新加载了（发生了重载） */
        tick_diff = (reload_val - current_tick) + last_tick;
    }
    
    last_tick = current_tick;
    
    /* 转换为毫秒并累加 */
    /* SysTick配置为100Hz（每10ms一次），所以 reload_val = 时钟频率/100 */
    /* 每毫秒的tick数 = reload_val / 10 */
    /* 经过的毫秒数 = tick_diff / (reload_val / 10) = (tick_diff * 10) / reload_val */
    uint32_t ms_elapsed = (tick_diff * 10) / reload_val;
    
    /* 如果SysTick计算的时间为0（可能因为调用频率高），使用计数器作为补充 */
    call_count++;
    if (ms_elapsed == 0 && call_count >= 100)
    {
        /* 假设主循环执行频率足够高，每100次调用约等于10ms */
        ms_elapsed = 10;
        call_count = 0;
    }
    else if (ms_elapsed > 0)
    {
        call_count = 0;  // 重置计数器
    }
    
    trx_timer_ms += ms_elapsed;
    
    /* 防止溢出 */
    if (trx_timer_ms > (TRX_TX_INTERVAL_MS * 2))
    {
        trx_timer_ms = TRX_TX_INTERVAL_MS;
    }
    
    /* 状态机轮询处理 */
    switch(trx_state)
    {
        case TRX_STATE_IDLE:
            /* 空闲状态：立即开始发送（从RX模式切换过来后立即发送） */
            /* 切换到TX模式 */
            rf_switch_mode(TX_MODE, XINCX_2_4G_CHANNEL);
            
            /* 准备发送数据 */
            tx_buff[0] = tx_cnt;
            tx_cnt++;
            rf24g_tx_irq_flag = false;
            
            /* 发送数据包 */
            rf_tx_packet(tx_buff, BUFF_LEN);
            LOGI("TX: sent packet %d\n", tx_cnt - 1);
            
            /* 切换到发送等待状态 */
            trx_state = TRX_STATE_TX_WAIT;
            trx_timer_ms = 0;
            last_tick = SysTick->VAL;
            call_count = 0;
            break;
            
        case TRX_STATE_TX_WAIT:
            /* 等待发送完成（非阻塞轮询） */
            if (rf24g_tx_irq_flag)
            {
                rf24g_tx_irq_flag = false;
                
                /* RF模块复位（确保状态清空） */
                rf_off_and_on();
                
                /* 切换到接收模式 */
                rf_switch_mode(RX_MODE, XINCX_2_4G_CHANNEL);
               // LOGI("RX: switched to receive mode\n");
                
                /* 切换到接收模式状态 */
                trx_state = TRX_STATE_RX_MODE;
                trx_timer_ms = 0;
                last_tick = SysTick->VAL;
                call_count = 0;
            }
            break;
            
        case TRX_STATE_RX_MODE:
            /* 接收模式：等待2秒，期间检查接收数据 */
            
            /* 检查是否有接收数据 */
            if (rf24g_rx_irq_flag) 
            {
                rf24g_rx_irq_flag = false;
                if (rx_len) 
                {
                    rx_cnt++;
                    LOGI("RX: received packet %d, len=%d\npayload:", rx_cnt, rx_len);
                    rf_buff_info(rx_buf, rx_len);
                }
            }
            
            /* 2秒后立即发送，不等待 */
            if (trx_timer_ms >= TRX_TX_INTERVAL_MS)
            {
              //  LOGI("RX: timeout (%d ms), switching to TX mode\n", trx_timer_ms);
                
                /* 直接切换到TX模式并发送 */
                rf_switch_mode(TX_MODE, XINCX_2_4G_CHANNEL);
                
                /* 准备发送数据 */
                tx_buff[0] = tx_cnt;
                tx_cnt++;
                rf24g_tx_irq_flag = false;
                
                /* 发送数据包 */
                rf_tx_packet(tx_buff, BUFF_LEN);
                LOGI("TX: sent packet %d\n", tx_cnt - 1);
                
                /* 切换到发送等待状态 */
                trx_state = TRX_STATE_TX_WAIT;
                trx_timer_ms = 0;
                last_tick = SysTick->VAL;
                call_count = 0;
            }
            else
            {
                /* 调试信息：显示剩余时间 */
                static uint32_t last_debug_time = 0;
                if ((trx_timer_ms - last_debug_time) >= 500)  // 每500ms打印一次
                {
             //      LOGI("RX: waiting... %d/%d ms\n", trx_timer_ms, TRX_TX_INTERVAL_MS);
                    last_debug_time = trx_timer_ms;
                }
            }
            break;
            
        default:
            trx_state = TRX_STATE_IDLE;
            trx_timer_ms = 0;
            last_tick = SysTick->VAL;
            break;
    }
}

void main_loop(void)
{
#if XINCX_RF_MODE == TX_MODE
    rf24g_tx_demo();
#elif XINCX_RF_MODE == RX_MODE
    rf24g_rx_demo();
#elif XINCX_RF_MODE == TRX_MODE
    rf24g_trx_simple_demo();
#endif
}

int main(void)
{
    /* Clock initialization */
    clock_init();

    /* Serial port initialization */
    app_uart_init();
    #ifdef USED_DCDC
		xc_pwr_dcdc_init(4);
		xc_pwr_dcdc_open();
		#endif
    /* rf 2.4g initialization configuration */
    rf24g_init();

    //rf_compatible_config();

#if (XINCX_RF_TRANS_RATE == DR_2M)
    /* Set 2M mode register configuration */
    /* Don't move this function interface */
    rf_2M_config();
#endif //(XINCX_RF_TRANS_RATE == DR_2M)

#if (XINCX_RF_NVIC_MODE)
    /* Enable RF2.4G interrupts */
    NVIC_EnableIRQ(RF24G_IRQn);
    /* Configure the RF2.4G interrupt priority */
    NVIC_SetPriority(RF24G_IRQn, 0);
#endif // XINCX_RF_NVIC_MODE

	xc_system_param_check_rf24g();

#if XINCX_RF_MODE == TX_MODE
    rf24g_tx_demo();
#elif XINCX_RF_MODE == RX_MODE
    rf24g_rx_demo();
#elif XINCX_RF_MODE == TRX_MODE
    /* TRX模式：在主循环中非阻塞轮询 */
    while(true)
    {
        rf24g_trx_simple_demo();
        /* 可以在这里添加其他非阻塞任务 */
    }
#else
    while(true);
#endif
}

void gpio_test(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLDOWN;
    gpio_cfg.Int            = NOT_INT;
    gpio_cfg.FunSel         = GPIO_Dx;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;

    gpio_cfg.Pin            = TEST_GPIO_1;
    xc_gpio_init(&gpio_cfg);
    xc_gpio_write_pin(TEST_GPIO_1, GPIO_PIN_RESET);

    gpio_cfg.Pin = TEST_GPIO_2;
    xc_gpio_init(&gpio_cfg);
    xc_gpio_write_pin(TEST_GPIO_2, GPIO_PIN_RESET);
}
