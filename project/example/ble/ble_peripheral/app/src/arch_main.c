/**
 ****************************************************************************************
 *
 * @file arch_main.c
 *
 * @brief Main loop of the application.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/*
 * INCLUDES
 ****************************************************************************************
 */

#include "rwip_config.h" // RW SW configuration
#include "xc_drv_pwr.h"
#if (USE_ROM_FLASH)
#include "xc6xxx_fmc_spi.h"
#endif // (USE_ROM_FLASH)
#include "app_task.h"
#include "rom_port.h"
#include "xc_drv_bor.h"
#if (BLE_TEST_MODE_SUPPORT)
#include "uart.h" // UART initialization
#endif            // (BLE_TEST_MODE_SUPPORT)

#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
#include "rf.h" // RF initialization
#endif          // BLE_EMB_PRESENT || BT_EMB_PRESENT

#if (PLF_NVDS)
#include "nvds.h" // NVDS definitions
#endif            // PLF_NVDS

#include "core_cm0.h"
#include "xc6xxx.h"
#include "xc6xxx_fmc_spi.h"
#include "xc_drv_fmc_spi.h"
#include "sleep.h"
#include "app_business.h"
/**
 ****************************************************************************************
 * @addtogroup DRIVERS
 * @{
 *
 *
 * ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */
/// NVDS location in FLASH : 0x000E0000 (896KB (1Mo - 128KB))
#define NVDS_FLASH_ADDRESS (0x0003F800) //((256-2)*1024)


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/*
 * MAIN FUNCTION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief RW main function.
 *
 * This function is called right after the booting process has completed.
 *
 * @return status   exit status
 ****************************************************************************************
 */

#define clrbit(x, y)       ((x) &= ~(1 << (y)))
#define AHB_CTL            clrbit(*(uint32_t volatile *)(0x40000000 + 0x130), 0)
#define _TOSTRING(s)       #s
#define TOSTRING(s)        _TOSTRING(s)

extern uint8_t adv_evt_start ; // adv  event
extern uint8_t evt_start ;     // conn event
extern volatile uint8_t sv_lock;
extern volatile uint8_t sv_txlen;
extern void clock_init(void);

void flash_init()
{
    uint32_t mid = 0;
    uint32_t flash_size;
    uint16_t flash_type;
    xc_fmc_spi_init_oprt();
    xc_fmc_spi_flash_wake_up();

    xc_fmc_spi_flash_rdid((uint8_t *)&mid);
    LOGI("Flash RDID: 0x%08x\n", mid);

    uint8_t ruid[16];
    xc_fmc_spi_flash_ruid(ruid);
    LOGI("Flash RUID11: ");
    for (int i = 0; i < 16; i++) {
        LOGI("%02x ", ruid[i]);
    }
    LOGI("\n");
#if (PLF_NVDS)
    if (false == flash_size_and_type_get(&flash_size, &flash_type)) {
        LOGI("Flash Memory size Get ERROR ! ");
        while (1)
            ;
    }

    nvds_space_init(flash_size);
#endif
    // if chip unique get failed,then use flash RUID
    if (false == xc_unique_identification_read(co_default_bdaddr.addr)) {
//        int iter = 0;
        LOGI("The chip does not have unique , then use flash RUID\n");
        memset(co_default_bdaddr.addr, 0, 6);
        for (int i = 0; i < 16; i++) {
            co_default_bdaddr.addr[i % 6] += ruid[i];
        }
    }

    LOGI("mac addr: %02x %02x %02x %02x %02x %02x\n", co_default_bdaddr.addr[0],
         co_default_bdaddr.addr[1], co_default_bdaddr.addr[2],
         co_default_bdaddr.addr[3], co_default_bdaddr.addr[4],
         co_default_bdaddr.addr[5]);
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

void wdt_init(void)
{
#if XTAL_32K
    WDT_InitCfg_t wdt_cfg ;

    wdt_cfg.WorkMode      = WDT_WORK_MODE1;
    wdt_cfg.ReloadValue   = WDT_CLK_32M_RESET_MODE1_2097152US;
    wdt_cfg.PclkSel       = WDT_WORK_32M;
    xc_ext32k_wdt_init(&wdt_cfg);
    xc_ext32k_wdt_start();
    NVIC_EnableIRQ(WDT_IRQn); 
#else

    WDT_InitCfg_t wdt_cfg ;

    wdt_cfg.WorkMode      = WDT_WORK_MODE0;
    wdt_cfg.ReloadValue   = WDT_CLK_32K_RESET_MODE0_2048MS;
    wdt_cfg.PclkSel       = WDT_WORK_32K;
    xc_wdt_init(&wdt_cfg);
    xc_wdt_start();

#endif
}
struct ADV_INFO adv_info;
void set_single_addr_name(uint8_t conidx, uint8_t reason)
{
    uint8_t para_buf[256];
    xc_fmc_spi_flash_read_page(((8*1024)-512), para_buf, FLASH_PAGE_SIZE);
    uint32_t addr=(para_buf[83]<<24)+(para_buf[82]<<16)+(para_buf[81]<<8)+(para_buf[80]);
    memset(&para_buf,0xff,6);
    memcpy(&adv_info.addr,&co_default_bdaddr.addr,6);
    memcpy(&para_buf,&adv_info,28);
    xc_fmc_spi_flash_write_page(addr-256-0x11000000, para_buf,
                                 FLASH_PAGE_SIZE);
}
/* Zero the host global variable. */
void rom_env_host_init()
{
    uint32_t *ptr = (uint32_t *)(0x10000800);
    memset(ptr, 0, 0x10001300 - 0x10000800);
    rom_env.prf_cleanup  = set_single_addr_name;
    rom_env.stack_printf = printf;
}

/* Add a protection field to determine if the stack is overflowing. */
void stack_tag()
{
    uint32_t StackPos;
    __IO uint32_t *pStack;
    StackPos = __get_MSP();
    printf("StackPos=0x%x\n", StackPos);
    // 0x800 is the size of the stack, which should be changed according to the
    // configuration of the project.
    pStack  = (uint32_t *)(StackPos - 0x800);
    *pStack = 0xa5a5a5a5;
}

void board_init()
{
    clock_init();
    app_uart_init();
	#ifdef USED_DCDC
		xc_pwr_dcdc_init(4);
		xc_pwr_dcdc_open();
		#endif
#if (POWER_ON)
    power_on_check();
#endif // (POWER_ON)
    LOGI("sdk version: %s build time: %s %s\n", TOSTRING(SDK_VERSION), __DATE__,
         __TIME__);
    // stack_tag();
    rom_env_host_init();
#if (SLEEP_ENABLE)
#if XTAL_32K
#else
    // xc_rc32k_calib_by_hw();
    xc_rc32k_calib_by_soft();
#endif// (XTAL_32K)
#endif // (SLEEP_ENABLE)
    rom_env_init();
    AHB_CTL;
    /*
     ************************************************************************************
     * Platform initialization
     ************************************************************************************
     */

//    // Initialize random process
//    srand(1);
}

__RAM_CODE __STATIC int8_t rf_rssi_convert(uint8_t rssi_reg)
{
    int8_t rssi_dbm;
    // uint16_t power_modem;

    if (rssi_reg < 128) {
        rssi_dbm = rssi_reg - 50;
    } else {
        rssi_dbm = rssi_reg - 256 - 50;
    }
    #if (CONN_RSSI_DEBUG)
    if(evt_start){
        printf("con rssi %d\n", rssi_dbm);
    }
    #endif
    return (rssi_dbm);
}

void bluetooth_init()
{
    uint32_t error = RESET_NO_ERROR;
#if (PLF_NVDS)
    flash_init();
    // Initialize NVDS module
    nvds_init(NVDS_FLASH_SIZE);
#endif // PLF_NVDS
    /*
     ************************************************************************************
     * RW SW stack initialization
     ************************************************************************************
     */
    NVIC_SetPriority((IRQn_Type)BLE_IRQn, 0);
    NVIC_EnableIRQ((IRQn_Type)BLE_IRQn);
#if defined(CFG_RSSI_ENABLE)
    // Initialize modem
    modem_init(1);
#else
    modem_init(0);
#endif // defined(CFG_RSSI_ENABLE)
    // Measure the single carrier and configure the correct frequency offset.
    // rf_xtal_cal_set(uint8_t set_value);
    rf_tx_power_set(TRANS_POWER_9_2DBM);
// Initialize RF
#if (BT_EMB_PRESENT || BLE_EMB_PRESENT)
    rf_init(&rwip_rf);
	rwip_rf.rssi_convert = rf_rssi_convert;
#endif // BT_EMB_PRESENT || BLE_EMB_PRESENT
    // Initialize RW SW stack
    rwip_init(error);

    uint32_t seed;
    rwip_time_t current_time = rwip_time_get();
    seed =  current_time.hs;
    seed += current_time.hus;
    //Init the random seed
    co_random_init(seed);

#if (BLE_TEST_MODE_SUPPORT)
    enter_test_mode();
#else  // (BLE_TEST_MODE_SUPPORT)
    // Initialize APP
    app_init();
#endif // (BLE_TEST_MODE_SUPPORT)
    // finally start interrupt handling
    GLOBAL_INT_START();
}


#if ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1))
__RAM_CODE void PendSV_Handler(void)
{
    if(adv_evt_start){        // adv  event
#if (ADV_EVENT_NOT_RUN_XIP ==1)
        while (!sv_lock)
            ;
#endif // (ADV_EVENT_NOT_RUN_XIP ==1)
    }else if(evt_start){      // conn event
#if (CONN_EVENT_NOT_RUN_XIP == 0)
        uint32_t nus  = sv_txlen * 8 + 148;
        uint32_t unit = 32;
        uint32_t temp;

        SysTick->CTRL = 0x00;
        SysTick->LOAD = unit * nus - unit + 1;

        SysTick->VAL  = 0;
        SysTick->CTRL = 0x05;

        do {
            temp = SysTick->CTRL;
            if (sv_lock) {
                break;
            }
        } while ((temp & 0x01) && (!(temp & (1 << 16))));
#endif // (CONN_EVENT_NOT_RUN_XIP == 0)

#if (CONN_EVENT_NOT_RUN_XIP == 1)
        while (!sv_lock)
            ;
#endif // (CONN_EVENT_NOT_RUN_XIP == 1)
    }

}
#endif // ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1))

#if (CONFIG_BT_WAKEUP_VIA_GPIO)
void gpio_intr_callback(uint64_t intr_sta)
{
    uint32_t value  = ((*(volatile uint32_t *)(0x53022044)));

    value          |= 1 << 14;
    ((*(volatile uint32_t *)(0x53022044))) = value;
}
#endif

#if (CONN_EVENT_NOT_RUN_XIP == 3)

#define     	__write_hw_reg32(reg,val)  ((*reg) = (val))
#define     	__read_hw_reg32(reg, val)  ((val) = (*reg))  

#define CPR_CTLAPBCLKEN_GRCTL    ((volatile unsigned *)(0x40000000 + 0x070))
#define CPR_AOCLKEN_GRCTL        ((volatile unsigned *)( 0x40002400 + 0x7C))	
#define		AO_GPIO_MODE	((volatile unsigned *)(0x40002000 + 0x0044))
#define		AO_GPIO_CTL						((volatile unsigned *)(0x40002000 + 0x0048))
	
void	Init_rtc_gpio(uint32_t	num,uint8_t inter_mode)
{
		uint32_t	val;
//	    if(!((inter_mode>=0x08) &&(inter_mode<=0x0c))) return;
		__write_hw_reg32(CPR_CTLAPBCLKEN_GRCTL, 0x20002);
		__write_hw_reg32(CPR_AOCLKEN_GRCTL, 0x20002);
    
		__read_hw_reg32(AO_GPIO_MODE , val);
		val &= ~(0x0f<<(num<<2));
		val |= (inter_mode<<(num<<2));
		__write_hw_reg32(AO_GPIO_MODE, val);
	
		__read_hw_reg32(AO_GPIO_CTL , val);
		val |= (1<<(8+num));
		__write_hw_reg32(AO_GPIO_CTL, val);
//	rtc_ao_gpio_mode__aogpio_debounce_en3__setf(1);
        NVIC_SetPriority(RTC_IRQn, 0x0);
		NVIC_EnableIRQ(RTC_IRQn);	    
}

#include "reg_ipcore.h"
#define EVT_TX_EN (0x1)
#define EVT_RX_EN (0x2)
__RAM_CODE void tx_on_delay()
{    

    uint8_t tx_rx_en = 0;
    tx_rx_en = ip_diagstat_diag0stat_getf();
    if (tx_rx_en & EVT_TX_EN){
        while(tx_rx_en & EVT_TX_EN){
            tx_rx_en = ip_diagstat_diag0stat_getf();
        };
    }
}
#endif // (CONN_EVENT_NOT_RUN_XIP == 3)

#if (defined(NOT_RUN_XIP_TX_ONLY))
void ble_tx_rx_on_irq_config()
{

	writel(0x53022040, 0);   
	// xc_gpio_fun_sel(3,0);
	// xc_gpio_mux_ctl(3,3); // en test_pin[0]
    // *((uint32_t volatile*)0x40000170)  =   0;
	xc_gpio_fun_sel(GPIO_2,0);
	xc_gpio_mux_ctl(GPIO_2,1); // en test_pin[1]
    *((uint32_t volatile*)0x40000178)  =   10;
    #if defined(NOT_RUN_XIP_TX_ONLY)
    *((uint32_t volatile*)0x40000178)  =   0;

    #endif // defined(NOT_RUN_XIP_TX_ONLY)
  	xc_pwr_pwrkey_init();
	Init_rtc_gpio(GPIO_2,0x00);
}
#endif // ( defined(NOT_RUN_XIP_TX_ONLY))

int main(void)
{   delay_ms(300);
    wdt_init();
    /* Set the broadcast address of the device. */
    board_init();
	    #ifdef USED_DCDC
		xc_pwr_dcdc_init(4);
		xc_pwr_dcdc_open();
		#endif
	#if (SLEEP_ENABLE)
    sleep_init();
#endif // (SLEEP_ENABLE)
	       {
        GPIO_InitCfg_t gpio_cfg = {0};
        gpio_cfg.Mux   = GPIO_Mux0;
        gpio_cfg.Pull  = GPIO_PULLUP;
        gpio_cfg.Int   = NOT_INT;
        gpio_cfg.Pin   = GPIO_6;
        gpio_cfg.Dir   = GPIO_DIR_INPUT;
        gpio_cfg.FunSel = GPIO_Dx;
        xc_gpio_init(&gpio_cfg);
    }
    bluetooth_init();
	
    //lvr bor_intr
    Bor_InitCfg_t bor_cfg = {
        .mode = BOR_MODE_INTRST,
        .rst_volt = BOR_RST_VOLT_1_76V,
    };
    xc_bor_init(&bor_cfg);

#if ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1) || defined(USE_64M_CRYSTAL))
    NVIC_SetPriority(PendSV_IRQn, 0xff);
    NVIC_EnableIRQ(PendSV_IRQn);
#endif // ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1) || defined(USE_64M_CRYSTAL))

#if (CONFIG_BT_WAKEUP_VIA_GPIO)
    uint32_t value  = ((*(volatile uint32_t *)(0x53022044)));
    value          |= 1 << 12;
    ((*(volatile uint32_t *)(0x53022044))) = value;
#endif // (CONFIG_BT_WAKEUP_VIA_GPIO)

#if (defined(NOT_RUN_XIP_TX_ONLY))
	ble_tx_rx_on_irq_config();
#endif // ( defined(NOT_RUN_XIP_TX_ONLY))
    xc_system_param_check();
#if (BLE_APP_PRESENT)
    while (1) {
        // schedule all pending events
        rwip_schedule();
         // ????????
        app_business_task_exec();
#if (SLEEP_ENABLE)
     //   sleep_schedule();
#endif // (SLEEP_ENABLE)

	    xc_wdt_reload();

    }
#endif // (BLE_APP_PRESENT)
}

/// @} DRIVERS
