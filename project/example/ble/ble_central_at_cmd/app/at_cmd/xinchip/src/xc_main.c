#include "xc_main.h"
#include "xc_head.h"
//#include "xc_secukey.h"
#include "../uart_task.h"

#include "xc6xxx.h"

static void hardware_time_init(void)
{
	RTC_InitCfg_t rtc_cfg = {0};

	rtc_cfg.Date.Sec = 0;
	rtc_cfg.Date.Min = 0;
	rtc_cfg.Date.Hour = 0;
	rtc_cfg.Date.Day = 0;
	rtc_cfg.Date.Week = 0;

	rtc_cfg.DateLimit.SecLimit = 60;
	rtc_cfg.DateLimit.MinLimit = 60;
	rtc_cfg.DateLimit.HourLimit = 24;

	rtc_cfg.MatchTime.ch = RTC_MATCH_T1;
	rtc_cfg.MatchTime.Sec = 0;
	rtc_cfg.MatchTime.Min = 0;
	rtc_cfg.MatchTime.Hour = 0;
	rtc_cfg.MatchTime.Week = RTC_MATCH_SATURDAY;
	rtc_cfg.MatchTimeEnable = false;

	rtc_cfg.SecIT_Enable = false;
	rtc_cfg.MinIT_Enable = false;
	rtc_cfg.HourIT_Enable = false;
	rtc_cfg.DayIT_Enable = false;

	xc_rtc_init(&rtc_cfg);
	xc_rtc_start();
}

__RAM_CODE uint32_t hardware_time_get(void)
{
	return rtc_ccvr_get() * 1000 + (rtc_rvr_get() * 1000) / 32768;
}

void xc_main_init(void)
{
	static uint8_t init_flag = 0;
	if (init_flag == 0)
	{
		init_flag = 1;

		xc_sys_init();
		xc_flash_init();
		xc_config_init();
	}
}

void xc_main_start(void)
{
	xc_debug("sdk version: %s, build time: %s %s\r\n", xc_sys_get_sdk_version(), __DATE__, __TIME__);

	// 1. system init
	xc_main_init();

	// 2. start hardware time
	hardware_time_init();

	// 3. start application
	uart_task_start();

	// 5. start user_main
	extern int user_main(void);
	user_main();
}

void xc_main_run(void)
{
	extern void xc_task_run(void);
	xc_task_run();

	extern int xc_flash_handle(void);
	xc_flash_handle();
}
