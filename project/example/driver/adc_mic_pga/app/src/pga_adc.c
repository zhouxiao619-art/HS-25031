/*!
 * \file      pga_adc.c
 *
 * \brief     Target pga adc implementation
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
#include "pga_adc.h"
#include  "key.h"
#include  "message.h"
#include "xc_drv_adc.h"
#include "xc_drv_gpio.h"

/*------------------------------------------------------------------------------------
                                            Macros
 -------------------------------------------------------------------------------------*/


/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
extern uint16_t xc_adc_data_average(uint16_t *data, uint16_t len);
 
#if (PGA_MIC_GET_VAL_DEMO_EN)
uint8_t get_start_flag = 1;
#endif

 
#if PGA_MIC_RECORD_DEMO_EN

mic_audio_t mic_audio;
mic_record_t record;

#if (DMA_ENABLE && (!defined(NO_SUPPORT_DMA)))
#define PLAY_BUFFER_LEN   (480*2)
uint32_t play_buffer[2][PLAY_BUFFER_LEN] = { 0 };
uint32_t volatile pos = 0;
bool play_buffer_id = 0;
void finish_callback(uint8_t eCode);
#endif
extern uint16_t xc_adc_data_average(uint16_t *data, uint16_t len);
/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
void mic_power_io_init(void);
void mic_power_on(void);
void mic_power_off(void);
#if (PCM_DATA_DEBUG_EN)
extern void xc_uart_send_byte(uint8_t reg_idx, uint8_t Byte);

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
void adc_uart_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux              = GPIO_Mux0;
    gpio_cfg.Pull             = GPIO_PULLUP;
    gpio_cfg.Int              = NOT_INT;

    gpio_cfg.Pin              = GPIO_5;
    gpio_cfg.Dir              = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel           = UART1_TX;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin    = GPIO_16;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    gpio_cfg.FunSel = UART1_RX;
    xc_gpio_init(&gpio_cfg);

    UART_InitCfg_t uart_cfg    = {0};

    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_STOP_1_BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_460800;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

    xc_uart_init(UART1_IDX, &uart_cfg);
}

void uart_seed_data(uint8_t data) { xc_uart_send_byte(UART1_IDX, data); }

#endif // (PCM_DATA_DEBUG_EN)

// Process the sampled ADC values
__RAM_CODE void audio_adc_rx_event_handler(uint16_t pga_adc_val)
{
	int16_t voice_data = 0;

#if (ADC_PWM_MODE == 0)
	mic_audio.sampling_count++;
	if (mic_audio.sampling_count < mic_audio.sampling_wait_count)
		return;
	mic_audio.sampling_count = 0;
#endif

#if (MIC_SAMPLING_DEBUG)	
	if (!record.audio_rx_stop_flag)
	{
		record.audio_adc_rx_con++;
	}

	if (!record.rec_time_con)
	{
		record.audio_rx_stop_flag = 1;
	}
#endif //MIC_SAMPLING_DEBUG

//	voice_data = pga_adc_val;
	voice_data = pga_adc_val + mic_audio.pga_offset_val;//add pga offset val

//	printf("%d\n",voice_data);

	if (voice_data > 2047)
	{
		voice_data =(((uint32_t)voice_data - 2048)*0x7fff/2048);
		//voice_data = (((uint32_t)voice_data - 2048)<<4);
		voice_data &= ~0x8000;
	}
	else{
		voice_data = (((uint32_t)2047 - voice_data)*0x7fff/2048);
		//voice_data = (((uint32_t)2047 - voice_data)<<4);
		voice_data = 0x7fff - voice_data;
		voice_data |= 0x8000;
	}

	//printf("%04x\n",voice_data);

	
	mic_audio.data_buff[mic_audio.save_buf_index][ mic_audio.data_rx_index ] = voice_data;
	
	mic_audio.data_rx_index++;
	
	if (mic_audio.data_rx_index >= MIC_SAMPLING_MAX_LEN)
	{
		mic_audio.data_rx_len = mic_audio.data_rx_index;
		mic_audio.data_rx_index = 0;
		mic_audio.save_buf_index = !mic_audio.save_buf_index;
		mic_audio.buf_full_flag = 1;
	}
}






#if (USE_XIP == 1)
/**
 * @brief       mic_pga_adc_sampling_set
 * @details
 * @param       void
 * @retval      void
 */

void mic_pga_adc_sampling_set(void)
{
	CLOCK_HFCLK_In_Typedef uclock_freq = xc_clock_hfclk_in_get();
#if	(SAMPLING_TYPE == MIC_SAMPLING_8K)
	
#if (ADC_FREQ_CLOCK == ADC_CLK_DIV_2)	
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 64;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 39;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 25;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 25;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 21;
	}
	
#elif (ADC_FREQ_CLOCK == ADC_CLK_DIV_4)
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 27;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 18;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 18;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 16;
	}
	
#else	
	//===========
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 64;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 18;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 11;
	}
#endif	
	
#else   //  (SAMPLING_TYPE == MIC_SAMPLING_16K)   16k  sampling

#if (ADC_FREQ_CLOCK == ADC_CLK_DIV_2)	
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 19;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 11;
	}
#elif (ADC_FREQ_CLOCK == ADC_CLK_DIV_4)
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 14;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 7;
	}
#else	
	//===========
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 9;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 6;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 6;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 5;//
	}
#endif	
	

#endif	
}

#else  //RAM
/**
 * @brief       mic_pga_adc_sampling_set
 * @details     
 * @param       void 
 * @retval      void 	
 */
void mic_pga_adc_sampling_set(void)
{
	CLOCK_HFCLK_In_Typedef uclock_freq = xc_clock_hfclk_in_get();
#if	(SAMPLING_TYPE == MIC_SAMPLING_8K)
	
#if (ADC_FREQ_CLOCK == ADC_CLK_DIV_2)	
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 64;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 39;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 25;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 25;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 20;
	}
#elif (ADC_FREQ_CLOCK == ADC_CLK_DIV_4)
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 27;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 8;
	}
#else	
	//===========
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 64;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 18;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 11;
	}
#endif	
	
#else   //16k采样

#if (ADC_FREQ_CLOCK == ADC_CLK_DIV_2)
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))	
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 19;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 12;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 10;
	}
#elif (ADC_FREQ_CLOCK == ADC_CLK_DIV_4)
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))	
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 14;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 9;
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 16;
	}
#else	
	//===========
	#if (!defined(NO_SUPPORT_HFCLK_BBPLL_128M) && !defined(NO_SUPPORT_HFCLK_BBPLL_96M))	
	if (uclock_freq  == CLOCK_HFCLK_IN_128M)
	{
		mic_audio.sampling_wait_count = 32;
	}
	else if (uclock_freq  == CLOCK_HFCLK_IN_96M)
	{
		mic_audio.sampling_wait_count = 9;
	}	
	else if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 5;//
	}
	#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		mic_audio.sampling_wait_count = 5;//
	}
	#endif // NO_SUPPORT_HFCLK_BBPLL_128M && NO_SUPPORT_HFCLK_BBPLL_96M
	else
	{
		mic_audio.sampling_wait_count = 5;//
	}
#endif	
	

#endif	
}

#endif  //USE_XIP == 1

/**
 * @brief       mic_pga_adc_sampling_set
 * @details
 * @param       void
 * @retval      void
 */
uint32_t pga_adc_data_uart_byte_delay(void)
{
	uint32_t delay = 0;
	CLOCK_HFCLK_In_Typedef uclock_freq = xc_clock_hfclk_in_get();
	
#if (ADC_FREQ_CLOCK == ADC_CLK_DIV_2)
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		delay = 210;
	}
	else
	{
		delay = 75;
	}
#else
	if (uclock_freq  == CLOCK_HFCLK_IN_64M)
	{
		delay = 210;
	}
	else
	{
		delay = 100;
	}
#endif	
	return delay;
}


/**
 * @brief       get_pga_offset_val
 * @details     
 * @param       void 
 * @retval      void 	
 */
  
int get_pga_offset_val(void)
{
	int 	offset_val_1 = 0;
	int 	offset_val_2 = 0;
	uint32_t sun_temp = 0;
	uint16_t adc_val;
	uint16_t get_val_con = 0;
	uint16_t range_offer = 53;
	PGA_InitCfg_t pga_cfg;
	
	memset(&pga_cfg,0x00,sizeof(pga_cfg));
	/*pga  init*/
	pga_cfg.gain2 	= PGA_MIC_GAIN2_DISABLE;
	pga_cfg.volr2 	= PGA_VOLR2_GAIN_8_0DB;
	pga_cfg.resadj	= PGA_ELECTRICITY_LEVEL5 | PGA_DIFFERENCE;
	pga_cfg.bias 	= PGA_PDBIAS_EN;
	pga_cfg.opa_ctrl= PGA_OPA_CTRL_SIGNAL_EN | PGA_OPA_CTRL_INPUT_SWAP_DISABLE | PGA_OPA_CTRL_ELECTRICITY_MIN;
	pga_cfg.pdopa 	= PDOPA_SIGNAL_EN;
	
    xc_pga_init(&pga_cfg);


	for(uint16_t i = 0; i < 200; i++)
	{
		audio_adc_start_get_value(PGA_ADC_CHANNEL,&adc_val);
		if (adc_val < (2047 + range_offer) && adc_val >(2047 - range_offer) && adc_val)
		{
			sun_temp += adc_val;
			get_val_con++;
			if (get_val_con >= 64)
			{
				offset_val_1 = sun_temp/get_val_con;
				get_val_con = 0;
				break;
			}
		}
		else
		{//error pga offset val
			sun_temp = 0;
			get_val_con = 0;
		}
	}
	
	memset(&pga_cfg,0x00,sizeof(pga_cfg));
	/*pga  init*/
	pga_cfg.gain2 	= PGA_MIC_GAIN2_DISABLE;
	pga_cfg.volr2 	= PGA_VOLR2_GAIN_0_0DB;
	pga_cfg.resadj	= PGA_ELECTRICITY_LEVEL5 | PGA_DIFFERENCE;
	pga_cfg.bias 	= PGA_PDBIAS_EN;
	pga_cfg.opa_ctrl= PGA_OPA_CTRL_SIGNAL_EN | PGA_OPA_CTRL_INPUT_SWAP_DISABLE | PGA_OPA_CTRL_ELECTRICITY_MIN;
	pga_cfg.pdopa 	= PDOPA_SIGNAL_EN;
	
    xc_pga_init(&pga_cfg);
	
	get_val_con = 0;
	sun_temp = 0;

	for(uint16_t i = 0; i < 200; i++)
	{
		audio_adc_start_get_value(PGA_ADC_CHANNEL,&adc_val);
		if (adc_val < (2047 + range_offer) && adc_val >(2047 - range_offer) && adc_val)
		{
			sun_temp += adc_val;
			get_val_con++;
			if (get_val_con >= 64)
			{
				offset_val_2 = sun_temp/get_val_con;
				get_val_con = 0;
				break;
			}
		}
		else
		{//error pga offset val
			sun_temp = 0;
			get_val_con = 0;
		}
	}
	
	printf("%d   %d\n",offset_val_1,offset_val_2);
	
	if ((offset_val_1 || offset_val_2) && offset_val_1 != offset_val_2)
	{//存在偏差的时候再进入计算
		if (offset_val_1 > offset_val_2)
		{
			offset_val_2 = (2047 - (offset_val_2 + MIC_GAIN_2_LEVEN));
		}
		else
		{
			offset_val_2 = (2047 - offset_val_2 + MIC_GAIN_2_LEVEN);
		}
	}
	else
	{
		offset_val_2 = 0;
	}
	
	return offset_val_2;
}



#endif // PGA_MIC_RECORD_DEMO_EN


/**
 * @brief       pga_init
 * @details
 * @param       void
 * @retval      void
 */

void app_pga_init(void)
{
	//DEBUG("audio_adc_ctrl_reg0 = %x\n", cpr_opa_ctrl_reg_get());

	GPIO_InitCfg_t GPIO_InitCfg = {0};

	GPIO_InitCfg.Mux = GPIO_Mux0;
	GPIO_InitCfg.FunSel = GPIO_Dx;
	GPIO_InitCfg.Pull = GPIO_NOPULL;
	GPIO_InitCfg.Dir = GPIO_DIR_INPUT;
	GPIO_InitCfg.Int = NOT_INT;
	GPIO_InitCfg.Pin = GPIO_0;
	xc_gpio_init(&GPIO_InitCfg);

	GPIO_InitCfg.Pin = GPIO_18;
	xc_gpio_init(&GPIO_InitCfg);

	PGA_InitCfg_t pga_cfg;
	
	memset(&pga_cfg,0x00,sizeof(pga_cfg));
	/*pga  init*/
	pga_cfg.gain2 	= (PGA_MIC_GAIN2TypeDef_t)MIC_GAIN_1_EN;
	pga_cfg.volr2 	= (PGA_VOLR2TypeDef_t)MIC_GAIN_2_LEVEN;
	pga_cfg.resadj	= PGA_ELECTRICITY_LEVEL5 | PGA_DIFFERENCE;
	pga_cfg.bias 	= PGA_PDBIAS_EN;
	pga_cfg.opa_ctrl= PGA_OPA_CTRL_SIGNAL_EN | PGA_OPA_CTRL_INPUT_SWAP_DISABLE | PGA_OPA_CTRL_ELECTRICITY_MIN;
	pga_cfg.pdopa 	= PDOPA_SIGNAL_EN;

	xc_pga_init(&pga_cfg);

	DEBUG("after audio_adc_ctrl_reg0 = %x\n", cpr_opa_ctrl_reg_get());
}

#if (PGA_MIC_RECORD_DEMO_EN)
#if (ADC_PWM_MODE)
void audio_adc_pwm_init(enum adc_fs fs)
{
    ADC_InitCfg_t adc_cfg;

    /* PWM0 and PWM1 can be mapped to other pins,
       PWM0 and PWM1 have inverted output.
     * DutyCycleAccLevel is 2
     * PWM_EN_MODE_EDGE_ALIGNED: PWM(HZ) = PWMCLK(16000000) / (DutyCycleAcc*(period+1))
     */
    PWM_InitCfg_t pwm_cfg;

    if (fs == adc_fs_8k) {
        pwm_cfg.DutyCycleAcc = 200;
        pwm_cfg.DutyCycle = 100;
        pwm_cfg.Period = 9;
    } else if (fs == adc_fs_16k) {
        pwm_cfg.DutyCycleAcc = 100;
        pwm_cfg.DutyCycle = 50;
        pwm_cfg.Period = 9;
    }
    pwm_cfg.Mode        = PWM_EN_MODE_EDGE_ALIGNED;
    pwm_cfg.InvertDelay = 0;
    pwm_cfg.InvertEnable = false;
    pwm_cfg.OutputInvertPin = GPIO_6;
    pwm_cfg.OutputPin = GPIO_1;
    pwm_cfg.SrcClk = PWM_CLK_SRC_32M_DIV;
    pwm_cfg.SrcEnable = PWM_EN_SEL_SELF;
    pwm_cfg.DivClk          = 0;
    
    xc_pwm_init(PWM0_IDX, &pwm_cfg);
    xc_pwm_start(PWM0_IDX);


    adc_cfg.Freq = (ADC_FreqTypeDef_t)ADC_FREQ_CLOCK;
    adc_cfg.RefVol = ADC_REF_VOL_3_3V;
    adc_cfg.SampEdge = ADC_SAMPEDGE_RISE;
    adc_cfg.ExtDataMode = ADC_EXT_DATA_MODE_32BIT;
    adc_cfg.ExtEdgeSel = ADC_EXT_EDGE_SEL_EXTERN_RISE;
    adc_cfg.ExtSampleNum = ADC_EXT_SAMPLE_NUM_1;
    adc_cfg.ExtTriggerSel = ADC_EXT_TRIGGER_SEL_PWM0;

    xc_adc_init(&adc_cfg);
    #if (DMA_ENABLE && (!defined(NO_SUPPORT_DMA)))
    adc_main_ctl__dmas_on__setf(1);
    #endif
    xc_adc_ch_not_auto_set(PGA_ADC_CHANNEL);

    xc_adc_fifo_req_len_set(ADC_FIFO_CTL_READ_REQ_THRESH_LEN_8);
    xc_adc_fifo_flush();
    xc_adc_it_set(adc_int_get());
}
#endif

#endif // (PGA_MIC_RECORD_DEMO_EN)

/**
 * @brief       audio_adc_init
 * @details     
 * @param       void 
 * @retval      void 	
 */
void audio_adc_init(void)
{
    #if (ADC_PWM_MODE && PGA_MIC_RECORD_DEMO_EN)
    audio_adc_pwm_init(adc_fs_16k);
    return;
    #else
    ADC_InitCfg_t adc_cfg;

    adc_cfg.Freq = (ADC_FreqTypeDef_t)ADC_FREQ_CLOCK;
    adc_cfg.RefVol = ADC_REF_VOL_3_3V;
    adc_cfg.SampEdge = ADC_SAMPEDGE_RISE;
    adc_cfg.ExtDataMode = ADC_EXT_DATA_MODE_32BIT;
    adc_cfg.ExtEdgeSel = ADC_EXT_EDGE_SEL_INTER;
    adc_cfg.ExtSampleNum = ADC_EXT_SAMPLE_NUM_16;
    adc_cfg.ExtTriggerSel = ADC_EXT_TRIGGER_SEL_PWM0;

    xc_adc_init(&adc_cfg);
    #if (DMA_ENABLE && (!defined(NO_SUPPORT_DMA)))
    adc_main_ctl__dmas_on__setf(1);
    #endif
    xc_adc_ch_not_auto_set(PGA_ADC_CHANNEL);

    xc_adc_fifo_req_len_set(ADC_FIFO_CTL_READ_REQ_THRESH_LEN_8);
    xc_adc_fifo_flush();
    xc_adc_it_set(adc_int_get());
    #endif
}


#if (PGA_MIC_RECORD_DEMO_EN)
/**
 * @brief       record_start
 * @details     
 * @param       void 
 * @retval      void 	
 */
void app_audio_record_start(void)
{
//	DEBUG("rec_start\n");
	audio_adc_init();
	#if (DMA_ENABLE == 0)
	xc_adc_enable_it(ADC_INT_FIFO_ERROR_INT_SET | ADC_INT_READ_REQ_INT_SET);
	NVIC_DisableIRQ(GADC_IRQn);
	#endif
	mic_audio.pga_offset_val = 0;//get_pga_offset_val();//get pga offset val
	//DEBUG("mic_audio.pga_offset_val: %d\n",mic_audio.pga_offset_val);
	/* Sample rate settings */
	#if (ADC_PWM_MODE == 0)
	mic_pga_adc_sampling_set();
	#endif

	#if (DMA_ENABLE == 0)
	NVIC_SetPriority((IRQn_Type)GADC_IRQn,0);
	NVIC_EnableIRQ(GADC_IRQn);
	#endif

    #if MIC_POWER_IO_EN
    mic_power_on();
    #endif
	/*pga init*/
	app_pga_init();
	mic_audio.sampling_count = 0;
#if (MIC_SAMPLING_DEBUG)	
	record.audio_adc_rx_con = 0;
	record.audio_rx_stop_flag = 0;
	record.rec_time_con = record.rec_time = 1000;// N * 5MS
#endif	//(MIC_SAMPLING_DEBUG)

	mic_audio.data_rx_index = 0;
	mic_audio.save_buf_index = 0;
	mic_audio.buf_full_flag = 0;
	mic_audio.data_rx_len = 0;
	mic_audio.save_data_buff_count = 0;
	mic_audio.get_buf_index = 0;
	memset(mic_audio.data_buff,0,sizeof(mic_audio.data_buff));

#if (MIC_SAMPLING_DEBUG )
	xc_timer_start(TIMER1_IDX);
#endif	//( MIC_SAMPLING_DEBUG)

	record.state = REC_START;

	xc_adc_enable();
    xc_adc_fifo_flush();
	#if ((DMA_ENABLE==1) && (!defined(NO_SUPPORT_DMA)))
	xc_dma_enable();
	uint16_t errorCode = xc_dma_start_transfer(DMA_CHANNEL0, finish_callback);
	if(errorCode != 0) {
        DEBUG("\nERROR: Failed to begin the interrupt transfer\n");
	}
	#endif
}

/**
 * @brief       record_stop
 * @details     
 * @param       void 
 * @retval      void 	
 */
void app_audio_record_stop(void)
{
	if (record.state == REC_STOP)
	{
		return;
	}

	xc_adc_disable();

	record.state = REC_STOP;
	
#if (MIC_SAMPLING_DEBUG )
	xc_timer_stop(TIMER1_IDX);
#endif //(MIC_SAMPLING_DEBUG )
	
	mic_audio.data_rx_len = mic_audio.data_rx_index;
	mic_audio.buf_full_flag = 0;
	//printf("xc_record_stop\n");

	#if ((DMA_ENABLE==1) && (!defined(NO_SUPPORT_DMA)))
	xc_dma_disable();
	#endif
#if MIC_POWER_IO_EN
    mic_power_off();
#endif
}

/**
 * @brief       app_get_record_state
 * @details     
 * @param       void 
 * @retval      record state	
 */
uint8_t app_get_record_state(void)
{
	return record.state;
}


/**
 * @brief       xc_get_record_buff_full_state
 * @details     
 * @param       void 
 * @retval      record state	
 */
uint8_t app_get_record_buff_full_state(void)
{
	return mic_audio.buf_full_flag;
}


/**
 * @brief       xc_get_record_buff_full_state
 * @details     
 * @param       void 
 * @retval      record state	
 */
void app_clr_record_buff_full_state(void)
{
	mic_audio.buf_full_flag = 0;
}



/**
 * @brief       app_audio_record_init
 * @details     
 * @param       void 
 * @retval      void 	
 */
void app_audio_record_init(void)
{
	memset(&record,0x00,sizeof(record));
	memset(&mic_audio,0x00,sizeof(mic_audio));
	
#if  (PCM_DATA_DEBUG_EN)	
	adc_uart_init();
#endif	// (PCM_DATA_DEBUG_EN)
	
	audio_adc_init();		//audio adc init and  get pga offset val
	//pga  init
	app_pga_init();			//RECORD PGA init
	
#if USER_KEY_EN	
	app_key_init();			//KEY  init 
#endif

#if MIC_POWER_IO_EN
	mic_power_io_init();
	mic_power_off();
#endif
	record.state = REC_STOP;
	
#if (MIC_SAMPLING_DEBUG  || USER_KEY_EN)
    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32M_DIV;
    timer_cfg.timer_mode    = TIMER_MODE_CYCLE;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_16MHzOr16K;
    // Timer0 Config & Start
    xc_timer_init(TIMER1_IDX, &timer_cfg);
    xc_timer_set_value(TIMER1_IDX,5000);
	
#if USER_KEY_EN	
	xc_timer_start(TIMER1_IDX);
#endif

#if (MIC_SAMPLING_DEBUG )
	app_audio_record_start();
//	printf("\\record.rec_time_con: %d\n",record.rec_time_con);
#endif //(MIC_SAMPLING_DEBUG )

#endif //(MIC_SAMPLING_DEBUG || USER_KEY_EN)
}


/**
 * @brief       app_key_message_process
 * @details     
 * @param       void 
 * @retval      void 	
 */
void app_key_message_process(uint16_t msg)
{	
	switch(msg)
	{
		case REC_KEY_LONG_DOWN:
			app_audio_record_start();
			DEBUG("app_audio_record_start\n");
			break;
		
		case REC_KEY_SHORT_UP:
		case REC_KEY_LONG_UP:
			
			app_audio_record_stop();
			DEBUG("app_audio_record_stop\n");
			break;
		
		default:
			break;
	}
}




/**
 * @brief       app_record_process
 * @details     
 * @param       void 
 * @retval      void 	
 */
  
void app_record_process(void)
{
//	uint16_t key_msg = 0;

#if  (PCM_DATA_DEBUG_EN)
	int len  = 0 ;
	int16_t voice_data = 0;
	uint16_t voice_adc_rx_index = 0;
	uint32_t uart_byte_delay = pga_adc_data_uart_byte_delay();
#endif	// (PCM_DATA_DEBUG_EN)
	

    { 
		
#if (MIC_SAMPLING_DEBUG)		
		if (record.audio_rx_stop_flag)
		{
			app_audio_record_stop();
			printf("mic_audio.pga_offset_val: %d   record.rec_time_con: %d\n",
				mic_audio.pga_offset_val,record.rec_time_con);
			printf("sampling: %d.%dKhz\n",
				(record.audio_adc_rx_con/(record.rec_time/200))/1000,(record.audio_adc_rx_con/(record.rec_time/200))%1000 );
            while(1);
		}
#endif	//MIC_SAMPLING_DEBUG	

		if (mic_audio.buf_full_flag)
		{
			mic_audio.buf_full_flag = 0;

#if PCM_DATA_DEBUG_EN
			voice_adc_rx_index = 0;
			len = MIC_SAMPLING_MAX_LEN;
			//gpio20 duration indicates how long it takes for the buffer to empty from full.
			while(voice_adc_rx_index < len)
			{
				voice_data = mic_audio.data_buff[!mic_audio.save_buf_index][voice_adc_rx_index];
				mic_audio.data_buff[!mic_audio.save_buf_index][voice_adc_rx_index] = 0;
				uart_seed_data( voice_data & 0xff );
				for(uint16_t i = 0; i < uart_byte_delay;i++);//
				uart_seed_data( ( voice_data>>8 ) & 0xff);
				for(uint16_t i = 0; i < uart_byte_delay;i++);//

				voice_adc_rx_index++;
			}
#endif			
		}
		
		app_key_message_process( app_key_message_get() );
		
    }
}

#if ((DMA_ENABLE==1) && (!defined(NO_SUPPORT_DMA)))
static volatile bool tfr_flag;
static volatile bool err_flag;

void err_callback(uint8_t eCode)
{
    // -------
    // This function is called by the IRQ handler.
    // We use this function to deal with interrupts that the DMA
    // driver is unable to cater for (these are application
    // specific). All of the interrupts handled by this function
    // are cleared by the DMA driver, so there's no need to clear here.
    // -------

    // Check the source of the interrupt

    if(eCode == DMA_IRQ_ERR) {
        // Just inform the application that this interrupt has occured.
        err_flag = true;
    }
}

void adc_dma_config(uint32_t *bufptr, uint32_t len)
{
    uint8_t errorCode = DMA_OK, chIndex;
    DMA_Chx_Cfg_t ch_cfg = { 0 };

    xc_dma_init();
    NVIC_EnableIRQ(DMA_IRQn);
    chIndex = xc_dma_get_channel_index(DMA_CHANNEL0);
    // Enable the interrupts on Channel zero
    errorCode = xc_dma_enable_channel_irq(DMA_CHANNEL0);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to enable channel %d interrupts\n",
              chIndex);
    }

    ch_cfg.sar = (uint32_t) 0x40018020;
    ch_cfg.dar = (uint32_t) bufptr;
    ch_cfg.ctl_src_msize = DMA_MSIZE_1;
    ch_cfg.ctl_dst_msize = DMA_MSIZE_1;
    ch_cfg.ctl_sinc = DMA_ADDR_NOCHANGE;
    ch_cfg.ctl_dinc = DMA_ADDR_INCREMENT;
    ch_cfg.ctl_src_tr_width = DMA_TRANS_WIDTH_32;
    ch_cfg.ctl_dst_tr_width = DMA_TRANS_WIDTH_32;
    ch_cfg.ctl_block_ts = len;
    ch_cfg.ctl_tt_fc = DMA_PRF2MEM_DMA;
    ch_cfg.cfg_src_per = GPADC_DMA_RX_HS_IF12;
    ch_cfg.cfg_hs_sel_src = DMA_HS_HARDWARE;
    ch_cfg.cfg_hs_sel_dst = DMA_HS_HARDWARE;
    ch_cfg.cfg_fifo_mode = DMA_FIFO_MODE_SINGLE;

    // Now we can intialise the channel configuration structure for
    // DMA channel 0 by loading the structure members with the
    // contents of the DMAC's channel 0 registers.
    errorCode = xc_dma_set_channel_config(DMA_CHANNEL0, &ch_cfg);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to initialise configuration\n");
    }

    xc_dma_set_listener(DMA_CHANNEL0, err_callback);
	xc_adc_fifo_flush();
}


void finish_callback(uint8_t eCode)
{
    if (eCode) return;

    xc_gpio_write_pin(GPIO_1, GPIO_PIN_SET);
    xc_gpio_write_pin(GPIO_1, GPIO_PIN_RESET);

    play_buffer_id = !play_buffer_id;

    tfr_flag = true;
    pos = 0;

    #if (DMA_MULTIPLE_TRANS_ENABLE)
    adc_dma_config((uint32_t *)&play_buffer[play_buffer_id],PLAY_BUFFER_LEN);
	xc_adc_fifo_flush();
    xc_dma_enable();
    uint16_t errorCode = xc_dma_start_transfer(DMA_CHANNEL0, finish_callback);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to begin the interrupt transfer\n");
    }
    #endif
}

uint8_t sampling_count = 0;
void adc_data_process(uint16_t pga_adc_val)
{
    uint16_t voice_data = 0;
    uint32_t uart_byte_delay = pga_adc_data_uart_byte_delay();

    sampling_count++;
    if (sampling_count < mic_audio.sampling_wait_count)
        return;
    sampling_count = 0;

    // voice_data = pga_adc_val;
    voice_data = pga_adc_val + mic_audio.pga_offset_val;//add pga offset val

    if (voice_data > 2047) {
        voice_data =(((uint32_t)voice_data - 2048)*0x7fff/2048);
        voice_data &= ~0x8000;
    } else{
        voice_data = (((uint32_t)2047 - voice_data)*0x7fff/2048);
        voice_data = 0x7fff - voice_data;
        voice_data |= 0x8000;
    }

    uart_seed_data( voice_data & 0xff );
    for(uint16_t i = 0; i < uart_byte_delay;i++);//
    uart_seed_data( ( voice_data>>8 ) & 0xff);	
    for(uint16_t i = 0; i < uart_byte_delay;i++);//
}
#endif //DMA_ENABLE

/**
 * @brief       mic_pga_adc_demo
 * @details
 * @param       void
 * @retval      void
 */
void mic_pga_adc_demo(void)
{
    app_audio_record_init();

    #if ((DMA_ENABLE==1) && (!defined(NO_SUPPORT_DMA)))
    adc_dma_config((uint32_t *)&play_buffer[play_buffer_id],PLAY_BUFFER_LEN);
    #endif

    while(1) {
        #if ((DMA_ENABLE==1) && (!defined(NO_SUPPORT_DMA)))
        if (tfr_flag && pos < PLAY_BUFFER_LEN) {
            uint32_t voice_data = play_buffer[play_buffer_id][pos++];
            ADC_FIFO_TypeDef_t *fifo_val = (ADC_FIFO_TypeDef_t*)&voice_data;
            if (fifo_val->chanel_1 == PGA_ADC_CHANNEL) {
                adc_data_process(fifo_val->value_1);
            }
            if (fifo_val->chanel_2 == PGA_ADC_CHANNEL) {
                adc_data_process(fifo_val->value_2);
            }
        }
        app_key_message_process( app_key_message_get() );
        #else
        app_record_process();
        #endif
    }
}


__RAM_CODE void timer1_callback(void *context)
{
    (void)context;
#if (  MIC_SAMPLING_DEBUG)
	if (record.rec_time_con)
	{
		record.rec_time_con--;
	}
#endif //( |MIC_SAMPLING_DEBUG)
	
#if USER_KEY_EN	
	 app_key_scan();
#endif
}

__RAM_CODE void audio_adc_it_callback(void)
{
    uint32_t adc_int;
    uint32_t val;

    ADC_FIFO_TypeDef_t *fifo_val = NULL;
  
    adc_int = xc_adc_it_get();
    if (!(adc_int & (ADC_INT_READ_REQ_INT_SET | ADC_INT_FIFO_ERROR_INT_SET))) {
        return;
    }
    // Switching the ADC on and off will affect the sampling rate and needs to be readjusted.
    fifo_val = (ADC_FIFO_TypeDef_t*)&val;

    for (int t=0; t <= ADC_FIFO_CTL_READ_REQ_THRESH_LEN_8; t++) {
        val = xc_adc_data_get();
        if (fifo_val->chanel_1 == PGA_ADC_CHANNEL) {
            audio_adc_rx_event_handler(fifo_val->value_1);
        }
        if(fifo_val->chanel_2 == PGA_ADC_CHANNEL) {
            audio_adc_rx_event_handler(fifo_val->value_2);
        }
    }

    xc_adc_fifo_flush();
}

__RAM_CODE void adc_intr_callback(void)
{
    audio_adc_it_callback();
}


#endif // (PGA_MIC_RECORD_DEMO_EN)


/**
**************************************************************************************
 * @brief       audio_adc_start_get_value
 * @details     The corresponding ADC sampling value is obtained according to the channel

 * @param[in]   Channel : The ADC sampling channel to be obtained
 * @param[in]	*adc_val: ADC sample storage area

 * @param[out]	void
 * @retval      void   
***************************************************************************************
*/
void audio_adc_start_get_value(ADC_ChannelTypeDef_t Channel, uint16_t *adc_val)
{
    uint32_t val;
    ADC_FIFO_TypeDef_t *fifo_val = NULL;
    uint32_t time_out            = 100000;
    uint8_t adc_count            = 0;
	uint16_t pga_adc_value[32] = {0};

    adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_DISABLE);

    adc_chan_ctl__select_chan__setf(Channel);

    adc_fifo_ctl__read_req_thresh__setf(ADC_FIFO_CTL_READ_REQ_THRESH_LEN_8);

    xc_adc_fifo_flush();

    adc_int_set(adc_int_get());

    adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_ENABLE);

    val = adc_int_raw_get();

    while (((val & ADC_INT_READ_REQ_INT_SET) != ADC_INT_READ_REQ_INT_SET) &&
           time_out) {
        __nop();

        val = adc_int_raw_get();
        time_out--;
    }

    if (time_out == 0) {
        DEBUG("adc time_out\n");
        return;
    }

    adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_DISABLE);

    fifo_val = (ADC_FIFO_TypeDef_t *)&val;

    for (int t = 0; t < ADC_FIFO_CTL_READ_REQ_THRESH_LEN_8; t++) {
        val = adc_fifo_get();

        if (fifo_val->chanel_1 != fifo_val->chanel_2) {
            DEBUG("channel error :%d\n", t);
            return;
        }

        if (fifo_val->chanel_1 != Channel) {
            DEBUG("channel error :%d\n", t);
            return;
        }

        pga_adc_value[adc_count++] = fifo_val->value_1;
        pga_adc_value[adc_count++] = fifo_val->value_2;
    }

    *adc_val = xc_adc_data_average(pga_adc_value, adc_count);
}

#if (PGA_MIC_GET_VAL_DEMO_EN)

/**
**************************************************************************************
 * @brief       audio_adc_start_get_value_no_wait
 * @details     non-wait mode , The corresponding ADC sampling value is obtained according to the channel non-wait mode

 * @param[in]   Channel : The ADC sampling channel to be obtained
 * @param[in]	  *adc_val: ADC sample storage area

 * @param[out]	void
 * @retval      void   
***************************************************************************************
*/
uint8_t audio_adc_start_get_value_no_wait(ADC_ChannelTypeDef_t Channel, uint16_t *adc_val)
{
  uint32_t val;
	ADC_FIFO_TypeDef_t *fifo_val = NULL;
  //uint32_t time_out            = 100000;
  uint8_t adc_count            = 0;
	uint16_t bat_adc_value[2 * ADC_FIFO_DOUT_LEN] = {0};

	if (get_start_flag)
	{
		adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_DISABLE);
		adc_chan_ctl__select_chan__setf(Channel);
		adc_fifo_ctl__read_req_thresh__setf(ADC_FIFO_CTL_READ_REQ_THRESH_LEN_1);
		xc_adc_fifo_flush();
		adc_int_set(adc_int_get());
		adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_ENABLE);
		get_start_flag = 0;
		return 0;
	}
	
	val = adc_int_raw_get();

	while (((val & ADC_INT_READ_REQ_INT_SET) != ADC_INT_READ_REQ_INT_SET) ) {
		return 0;
	}

	get_start_flag = 1;
	adc_main_ctl__adc_en__setf(ADC_MAIN_CTL_ADC_EN_DISABLE);

	fifo_val = (ADC_FIFO_TypeDef_t *)&val;

	for (int t = 0; t < ADC_FIFO_CTL_READ_REQ_THRESH_LEN_1; t++) {
        val = adc_fifo_get();

        if (fifo_val->chanel_1 != fifo_val->chanel_2) {
						//DEBUG("channel error :%d\n", t);
            continue;
        }

        if (fifo_val->chanel_1 != Channel) {
            //DEBUG("channel error :%d\n", t);
            continue;
        }

        bat_adc_value[adc_count++] = fifo_val->value_1;
        bat_adc_value[adc_count++] = fifo_val->value_2;
    }
    *adc_val = xc_adc_data_average(bat_adc_value, adc_count);
	//*adc_val = bat_adc_value[1];
	
	return 1;
}


/**
 * @brief       mic_pga_adc_demo
 * @details
 * @param       void
 * @retval      void
 */
void pga_mic_adc_get_val_demo(void)
{
	uint16_t mic_val = 0;
	
	audio_adc_init();		//audio adc init and  get pga offset val
	//pga  init
	app_pga_init();			//RECORD PGA init
	
	while(1)
	{
		if (audio_adc_start_get_value_no_wait(PGA_ADC_CHANNEL,&mic_val))
		{
			get_start_flag = 1;
			if (mic_val > 2300 || mic_val < 1800)
			printf("mic_val : %d\n",mic_val);
			delay_ms(3);
		}
	}
}


#endif


#if MIC_POWER_IO_EN

void mic_power_io_init(void) {
    GPIO_InitCfg_t GPIO_InitCfg = {0};

    GPIO_InitCfg.Mux = GPIO_Mux0;
    GPIO_InitCfg.FunSel = GPIO_Dx;
    GPIO_InitCfg.Pull = GPIO_PULLDOWN;
    GPIO_InitCfg.Dir = GPIO_DIR_INPUT;
    GPIO_InitCfg.Int = NOT_INT;
    GPIO_InitCfg.Pin = MIC_POWER_IO_PIN;

    if (MIC_POWER_IO_PIN == GPIO_11 || MIC_POWER_IO_PIN == GPIO_12 || MIC_POWER_IO_PIN == GPIO_13) {
        GPIO_InitCfg.Mux = GPIO_Mux1;
    } else {
        GPIO_InitCfg.Mux = GPIO_Mux0;
    }

    xc_gpio_init(&GPIO_InitCfg);
}

void mic_power_on(void) {
    xc_gpio_direction_config(MIC_POWER_IO_PIN, GPIO_DIR_OUTPUT);
    xc_gpio_write_pin(MIC_POWER_IO_PIN, GPIO_PIN_SET);
}

void mic_power_off(void) {
    xc_gpio_direction_config(MIC_POWER_IO_PIN, GPIO_DIR_INPUT);
    xc_gpio_pull_config(MIC_POWER_IO_PIN, GPIO_PULLDOWN);
}

#endif
