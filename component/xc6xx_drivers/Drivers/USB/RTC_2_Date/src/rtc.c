/*!
 * \file      rtc.c
 *
 * \brief     Target rtc implementation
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
#include "rtc.h"

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------
 -----------------------------------------*/
#define MANUF_UTC_SEC 1680516516 // rtc start time

/*------------------------------------------------------------------------------------
                                            Constant
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                          Local Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                          Global Variables
 -------------------------------------------------------------------------------------*/
volatile uint32_t Utc_TotalSec = MANUF_UTC_SEC;
// Test val
uint8_t Sec_Flag               = false;

/*------------------------------------------------------------------------------------
                                            Functions
 ------------------------------------------------------------------------------------*/
/**
 * @brief       RTC handler func
 * @param       xinc_drv_rtc_int_type_t - type
 * @retval      void
 */
uint8_t Sec_Callback(void)
{
    Utc_TotalSec += 1;
    Sec_Flag      = true;
    return 0;
}

/**
 * @brief       RTC config func
 * @param       void
 * @retval      void
 */
void RTC_Config(void)
{
    // Initialize RTC instance
    RTC_InitCfg_t rtc_cfg = {0};
    NVIC_DisableIRQ(RTC_IRQn);

    //    rtc_cfg.Date.Sec  = 0;
    //    rtc_cfg.Date.Min  = 0;
    //    rtc_cfg.Date.Hour = 18;
    //    rtc_cfg.Date.Day  = 93;
    //    rtc_cfg.Date.Week = 1;
    rtc_cfg.Date.Sec            = 0;
    rtc_cfg.Date.Min            = 45;
    rtc_cfg.Date.Hour           = 19;
    rtc_cfg.Date.Day            = 340;
    rtc_cfg.Date.Week           = 2;

    rtc_cfg.DateLimit.SecLimit  = 60;
    rtc_cfg.DateLimit.MinLimit  = 60;
    rtc_cfg.DateLimit.HourLimit = 24;

    rtc_cfg.MatchTimeEnable     = false;

    rtc_cfg.SecIT_Enable        = true;
    rtc_cfg.MinIT_Enable        = false;
    rtc_cfg.HourIT_Enable       = false;
    rtc_cfg.DayIT_Enable        = false;

    // Rtc enable
    xc_rtc_init(&rtc_cfg);
    NVIC_EnableIRQ(RTC_IRQn);
    xc_rtc_start();
}
