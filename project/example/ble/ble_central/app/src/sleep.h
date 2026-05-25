#ifndef _SLEEP_H_
#define _SLEEP_H_

#if (POWER_ON)

#define POWER_KEY_SCAN_COUNT       4000
#define GENERAL_RESLEEP_TIME_COUNT 30
#define POWER_ON_TIME              1200  
#define POWER_OFF_TIME             1200 
#define TOUCH_KEY                  GPIO_4

#endif //(POWER_ON)

void sleep_init(void);
void sleep_schedule(void);
void enter_cpu_sleep(void);

#endif //_SLEEP_H_


