/*!
 * \file      aotimer.c
 *
 * \brief     Target aotimer implementation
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
#include "aotimer.h"
#include "xc_drv_aotimer.h"

/*------------------------------------------------------------------------------------
	                                     Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
AOTimerStatus_t aotimer_status = 
{
    .ao_t0_flag = false,
    .ao_t1_flag = false,		
};

/*------------------------------------------------------------------------------------
	                                  Func Prototype
 -------------------------------------------------------------------------------------*/
 
/*------------------------------------------------------------------------------------
	                                    Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       timer_demo
 * @details     
 * @param       void 
 * @retval      void 	
 */
void aotimer_demo(void)
{
    DEBUG("__AOTIMER_DEMO__\r");
    
    uint32_t us = 1000*1000;
    AOTimer_InitCfg_t aotimer_cfg;
    
    aotimer_cfg.aotimer_mode = AOTIMER_MODE_CYCLE;
    
    xc_aotimer_init(AOTIMER0_IDX, &aotimer_cfg);
    xc_aotimer_set_value(AOTIMER0_IDX, us);
    
    xc_aotimer_start(AOTIMER0_IDX);
    NVIC_EnableIRQ((IRQn_Type)(TIMER_AO0_IRQn));

    
    xc_aotimer_init(AOTIMER1_IDX, &aotimer_cfg);
    xc_aotimer_set_value(AOTIMER1_IDX, us+1000);
    
    xc_aotimer_start(AOTIMER1_IDX);
    NVIC_EnableIRQ((IRQn_Type)(TIMER_AO1_IRQn));
    
    while(1)
    {
        if(aotimer_status.ao_t0_flag == true)
        {
            DEBUG("__AOTIMER0__\n");
            aotimer_status.ao_t0_flag = false;
        }
        
        if(aotimer_status.ao_t1_flag == true)
        {
            DEBUG("__AOTIMER1__\n");
            aotimer_status.ao_t1_flag = false;
        }
    }
}

/**
 * @brief       aotimer0_callback
 * @details     AOTimer0 handler callback function
 * @param       void *context
 * @retval      void	
 */
__RAM_CODE void aotimer0_callback(void *context)
{
    aotimer_status.ao_t0_flag = true;
}

/**
 * @brief       aotimer1_callback
 * @details     AOTimer1 handler callback function
 * @param       void *context
 * @retval      void	
 */
__RAM_CODE void aotimer1_callback(void *context)
{
    aotimer_status.ao_t1_flag = true;
}

