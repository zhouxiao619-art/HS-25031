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
#include "xc6xxx.h"
#include "usbd_core.h"
#include "usb_device.h"
#include "usbd_hid_mouse.h"
#include "rf_2_4g_main.h"

/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                    Global Variables
 -------------------------------------------------------------------------------------*/


/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
void SysTick_Callback(void)
{

}
 
void clock_init(void)
{
    CLOCK_InitCfg_t clock_cfg;

    clock_cfg.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
    clock_cfg.hfclk_in  = CLOCK_HFCLK_IN_48M;
    clock_cfg.lfclk_src = CLOCK_LFCLK_SRC_RC;

    if (clock_cfg.lfclk_src == CLOCK_LFCLK_SRC_XTAL) {
        clock_cfg.lfclk_in = CLOCK_LFCLK_IN_32768;
    } else if (clock_cfg.lfclk_src == CLOCK_LFCLK_SRC_RC) {
        clock_cfg.lfclk_in = CLOCK_LFCLK_IN_32K;
    }

    xc_clock_init_cfg(&clock_cfg);

    SysTick_Config(xc_clock_hfclk_in_get() / 100);
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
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


#ifdef APP_USB_MOUSE_FAST_SEND_DATA
void app_usb_mouse_fast_send_data(USBD_HandleTypeDef *pdev)
{
    uint8_t data[4];
    GLOBAL_INT_DISABLE();
    GetPointerData(data);
    (void)USBD_LL_Transmit(pdev, HID_MOUSE_EPIN_ADDR, data, HID_MOUSE_EPIN_SIZE);
    GLOBAL_INT_RESTORE();
}
#endif

void app_usb_mouse_send_data(uint8_t *data)
{
    GLOBAL_INT_DISABLE();
    USBD_HID_Mouse_FirstSendReport(&hUsbDeviceFS, data, HID_MOUSE_EPIN_SIZE);
    GLOBAL_INT_RESTORE();
}

volatile uint8_t rf_2_4g_mouse_data_ready = 0;
extern uint8_t rx_buff[256];
int main(void)
{   
		/* Clock initialization */
    clock_init();
	
		/* Serial port initialization */
    app_uart_init( );
		DEBUG("__USB_HID_2_4G_MOUSE_DEMO__\n");
		/* USB Device Initialization */
    USB_DEVICE_Init( );
	
		/* rf 2.4g initialization configuration */
		rf24g_init();
		rf_compatible_config();

#if (XINCX_RF_TRANS_RATE == DR_2M)
    /* Set 2M mode register configuration */
    /* Don't move this function interface */
    rf_2M_config();
#endif //(XINCX_RF_TRANS_RATE == DR_2M)

#if (XINCX_RF_NVIC_MODE)

    /* Enable RF2.4G interrupts */
    NVIC_EnableIRQ(RF24G_IRQn);
    /* Configure the RF2.4G interrupt priority */
    NVIC_SetPriority(RF24G_IRQn, 1);
#endif // XINCX_RF_NVIC_MODE
    /* Set the communication mode */
    rf_switch_mode(XINCX_RF_MODE, XINCX_2_4G_CHANNEL);

#if (XINCX_RF_MODE == TRX_MODE) 
    timer_init(RF_TX_TIMERx, SEND_TIMERMS_CNT);
#endif
#ifdef DEBUG_LOG
    /* Register information printing */
    rf_dump_log();
#endif // DEBUG_LOG

    while(1)
    {
			rf_transmit();
#if (XINCX_RF_MODE == RX_MODE)
			if(rf_2_4g_mouse_data_ready)
			{
				app_usb_mouse_send_data(rx_buff); 
				memset(rx_buff,0,sizeof(rx_buff));
				rf_2_4g_mouse_data_ready = 0;
			}
#endif
    }
}
