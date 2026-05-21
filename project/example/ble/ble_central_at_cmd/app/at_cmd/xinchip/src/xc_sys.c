#include "xc_main.h"
#include "xc_head.h"

#include "xc6xxx.h"

static sys_event_callback_t g_sys_event_callback = NULL;

static void hardware_reset(void)
{
	WDT_InitCfg_t wdt_cfg;

	NVIC_EnableIRQ(WDT_IRQn);
	wdt_cfg.WorkMode = WDT_WORK_MODE0;
	wdt_cfg.ReloadValue = WDT_CLK_32M_RESET_MODE1_65536US;
	wdt_cfg.PclkSel = WDT_WORK_32M;
	xc_wdt_init(&wdt_cfg);
	xc_wdt_start();
}

const char *xc_sys_get_sdk_version(void)
{
	return SDK_VER;
}

uint32_t xc_sys_get_time(void)
{
	extern uint32_t hardware_time_get(void);
	return hardware_time_get();
}

void xc_sys_reset(void)
{
	if (g_sys_event_callback)
		g_sys_event_callback(SYS_EVENT_REBOOT, NULL);

	hardware_reset();
	while (1)
		;
}

void xc_sys_wait_us(uint32_t us)
{
	delay_us(us);
}

#if (SLEEP_ENABLE)
#if CONFIG_SUPPORT_DEEPSLEEP
void xc_sys_enter_deepsleep(int wake_gpio, int wake_level)
{
	uint8_t wake_pin = ((wake_gpio & 0xFF) + GPIO_0);

	system_sleep_init();
	// PWRKEY Initialization is required after deep sleep wakeup
	xc_pwr_pwrkey_init();
	if (wake_gpio != NOPIN)
		xc_pwr_pwrkey_deepsleep_wake_config(wake_pin, !wake_level);
	system_deepsleep_cfg();

	int xc_gpio_configure_sleep_check(void);
	xc_gpio_configure_sleep_check();

	while (1)
	{
		xc_deep_sleep();
	}
}
#endif
#endif

int xc_sys_register_event(sys_event_callback_t p_callback)
{
	g_sys_event_callback = p_callback;
	return XC_SUCCESS;
}

int xc_sys_init(void)
{
	return XC_SUCCESS;
}
