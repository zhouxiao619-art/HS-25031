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

#include "xc6xxx.h"
#include "xc_drv_fmc_spi.h"
#include "xc_main.h"
#include "xc_head.h"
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
#define NVDS_FLASH_ADDRESS (0x0003E000)

/// NVDS size in RAM : 0x00010000 (128KB)
#define NVDS_FLASH_SIZE    (0x00000200)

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

void flash_init()
{
    // uint32_t mid = 0;
//    uint32_t flash_size;
//    uint16_t flash_type;
    // xc_fmc_spi_init_oprt();
    // xc_fmc_spi_flash_wake_up();

    // xc_fmc_spi_flash_rdid((uint8_t *)&mid);
    // LOGI("Flash RDID: 0x%08x\n", mid);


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
        uint8_t ruid[16];
        xc_fmc_spi_flash_ruid(ruid);
        LOGI("Flash RUID11: ");
        for (int i = 0; i < 16; i++) {
            LOGI("%02x ", ruid[i]);
        }
        LOGI("\n");
        LOGI("The chip does not have unique , then use flash RUID\n");
        memset(co_default_bdaddr.addr, 0, 6);
        for (int i = 0; i < 16; i++) {
            co_default_bdaddr.addr[i % 6] += ruid[i];
        }
    }
    xc_main_init();
    uint8_t ble_addr[6];
    xc_ble_get_mac(ble_addr);
    co_default_bdaddr.addr[0] = ble_addr[5];
    co_default_bdaddr.addr[1] = ble_addr[4];
    co_default_bdaddr.addr[2] = ble_addr[3];
    co_default_bdaddr.addr[3] = ble_addr[2];
    co_default_bdaddr.addr[4] = ble_addr[1];
    co_default_bdaddr.addr[5] = ble_addr[0];
}

#define clrbit(x, y) ((x) &= ~(1 << (y)))
#define AHB_CTL      clrbit(*(uint32_t volatile *)(0x40000000 + 0x130), 0)
#define _TOSTRING(s) #s
#define TOSTRING(s)  _TOSTRING(s)

extern void clock_init(void);
void app_uart_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux1;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;
    gpio_cfg.FunSel         = UART0_TX;

    gpio_cfg.Pin            = GPIO_12;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.FunSel = UART0_RX;
    gpio_cfg.Pin    = GPIO_13;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    xc_gpio_init(&gpio_cfg);

    UART_InitCfg_t uart_cfg      = {0};

    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_STOP_1_BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_115200;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

    xc_uart_init(UART0_IDX, &uart_cfg);
    gpio_cfg.FunSel = GPIO_Dx;
    gpio_cfg.Pin = GPIO_18;
    gpio_cfg.Dir = GPIO_DIR_INPUT;
    xc_gpio_init(&gpio_cfg);
    gpio_cfg.FunSel = GPIO_Dx;
    gpio_cfg.Pin = GPIO_19;
    gpio_cfg.Dir = GPIO_DIR_INPUT;
    xc_gpio_init(&gpio_cfg);
}
void wdt_init(void)
{
    WDT_InitCfg_t wdt_cfg ;

    wdt_cfg.WorkMode      = WDT_WORK_MODE0;
    wdt_cfg.ReloadValue   = WDT_CLK_32K_RESET_MODE0_2048MS;
    wdt_cfg.PclkSel       = WDT_WORK_32K;
    xc_wdt_init(&wdt_cfg);
    xc_wdt_start();
}

void system_lightsleep_cfg()
{
#if (USE_XIP != 1)
    cprao_aon_puctrl1_set(0x4); /* puctrl1= 0x4 , SSI0RX must pulldown*/
#endif
    cprao_aon_sys_time_set((RST_READY_TIME << 12) | (OSC32_STABLE_TIME));

    xc_pwr_pd_lightsleep_set();
    xc_pwr_sleepsrc_mask_set(0x1e001e);
    xc_pwr_osc_off();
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

void board_init()
{
    clock_init();

    app_uart_init();

    LOGI("sdk version: %s build time: %s %s\n", TOSTRING(SDK_VERSION), __DATE__,
         __TIME__);
//    xc_fmc_spi_init_oprt();
#if (SLEEP_ENABLE)
    // xc_rc32k_calib_by_hw();
// xc_rc32k_calib_by_soft();
#endif // (SLEEP_ENABLE)
    rom_env_host_init();
    rom_env_init();
    AHB_CTL;

    // Initialize random process
    // srand(1);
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
    flash_init();
#if (PLF_NVDS)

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
    rf_tx_power_set(TRANS_POWER_0_5DBM);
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
extern uint8_t adv_evt_start ; // adv  event
extern uint8_t evt_start ;     // conn event
extern volatile uint8_t sv_lock;
extern volatile uint8_t sv_txlen;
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

#if (FLASH_TEST_IN_INTERRUPT)
void flash_test_in_interrupt(void)
{
    uint8_t wr_data[10] = {0x63,0x89,0x63,0x89,0x63,0x89};
    uint8_t rd_data[10] ={0};
    // Timer 1 can be used for flash, interrupt priority is lower than bluetooth, then higher than other interrupts.
    // Operate flash in timer 1 interrupt context, no need to lock interrupt, won't affect bluetooth send/receive packets.
    // xc_fmc_spi_flash_write(0x32000 , wr_data, sizeof(wr_data));
    xc_fmc_spi_flash_write_page(0x32000, wr_data,
                                        sizeof(wr_data));
    xc_fmc_spi_flash_read(0x32000 , rd_data, sizeof(rd_data));
    for(uint8_t i = 0;i<sizeof(rd_data);i++)
    {
        printf(" %02x ",rd_data[i]);
    }
    printf("\r\n");
}


void timer_init(uint8_t timer_idx,uint32_t us)
{
    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_16MHzOr16K;
    timer_cfg.timer_mode = TIMER_MODE_CYCLE; 
    
    xc_timer_init(timer_idx, &timer_cfg);
    xc_timer_set_value(timer_idx, us);
    xc_timer_start(timer_idx);
    NVIC_SetPriority((IRQn_Type)TIMER0_IRQn + timer_idx, 1);
}

void timer1_callback(void *context) {
    flash_test_in_interrupt();
}
#endif // (FLASH_TEST_IN_INTERRUPT)


#if (FLASH_TEST_IN_TASK)
void flash_test_in_task(void)
{
    uint8_t wr_data[10] = {0x63,0x89,0x63,0x89,0x63,0x89};
    static uint8_t wr_cnt= 0;
    uint8_t rd_data[10] ={0};
    wr_cnt++;
    if(wr_cnt >= 252)
    {
        wr_cnt = 0;
    }
    wr_data[9] = wr_cnt;
    GLOBAL_INT_DISABLE();
    xc_fmc_spi_flash_write_page(0x32000, wr_data,
                                        sizeof(wr_data));
    xc_fmc_spi_flash_read(0x32000 , rd_data, sizeof(rd_data));
    
    GLOBAL_INT_RESTORE();
    for(uint8_t i = 0;i<sizeof(rd_data);i++)
    {
        printf(" %02x ",rd_data[i]);
    }
    printf("\r\n");
}
#endif // (FLASH_TEST_IN_TASK)

#if (FLASH_TEST_IN_BLUETOOTH_GAP)
#include "rwip_int.h"
extern struct rwip_env_tag        rwip_env;
void flash_test_in_bluetooth_gap(void)
{
    uint8_t wr_data[10] = {0x63,0x89,0x63,0x89,0x63,0x89};
    static uint8_t wr_cnt= 0;
    uint8_t rd_data[10] ={0};
    wr_cnt++;
    if(wr_cnt >= 252)
    {
        wr_cnt = 0;
    }
    wr_data[9] = wr_cnt;

    if (rwip_env.prevent_sleep != 0)
        return;

    rwip_time_t current_time;
    current_time = rwip_time_get();
    // Get the most recent Bluetooth event interval.
    int32_t duration = CLK_DIFF(current_time.hs, rwip_env.timer_arb_target); //312.5us
    if(duration < 64){                                                       // 20ms = 64*312.5
         return;
    }

    GLOBAL_INT_DISABLE();
    xc_fmc_spi_flash_write_page(0x32000, wr_data,
                                        sizeof(wr_data));
    xc_fmc_spi_flash_read(0x32000 , rd_data, sizeof(rd_data));

    GLOBAL_INT_RESTORE();
   for(uint8_t i = 0;i<sizeof(rd_data);i++)
   {
       printf(" %02x ",rd_data[i]);
   }
   printf("\r\n");
}
#endif // (FLASH_TEST_IN_BLUETOOTH_GAP)

int main(void)
{
    wdt_init();
    board_init();
    bluetooth_init();

    //lvr bor_intr
    Bor_InitCfg_t bor_cfg = {
        .mode = BOR_MODE_INTRST,
        .rst_volt = BOR_RST_VOLT_1_76V,
    };
    xc_bor_init(&bor_cfg);

#if ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1))
    NVIC_SetPriority(PendSV_IRQn, 0xff);
    NVIC_EnableIRQ(PendSV_IRQn);
#endif // ((ADV_EVENT_NOT_RUN_XIP ==1) || (CONN_EVENT_NOT_RUN_XIP == 0) || (CONN_EVENT_NOT_RUN_XIP == 1))
#if (FLASH_TEST_IN_INTERRUPT)
    timer_init(TIMER1_IDX,1000*1000); 
#endif //(FLASH_TEST_IN_INTERRUPT)
    xc_system_param_check();
    // rf_test_pin_init();
     xc_main_start();
    extern int xc_ble_status_callback(int status);
    xc_ble_status_callback(BLE_EVENT_INIT);
#if (BLE_APP_PRESENT)
    while (1) {
        // schedule all pending events
        rwip_schedule();
        xc_main_run();
#if (SLEEP_ENABLE)
        sleep_schedule();
#endif // (SLEEP_ENABLE)
     xc_wdt_reload();
    }
#endif // (BLE_APP_PRESENT)
}

/// @} DRIVERS
