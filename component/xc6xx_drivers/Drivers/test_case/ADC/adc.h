/*!
 * \file      adc.h
 *
 * \brief     The head file of adc.c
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C"
{
#endif

/*-----------------------------------------------------------------------------------
                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

    /*------------------------------------------------------------------------------------
                                            Macros
        -------------------------------------------------------------------------------------*/

    /*------------------------------------------------------------------------------------
                                        TypeDef
        -------------------------------------------------------------------------------------*/

    /*------------------------------------------------------------------------------------
                                        Global Variables
        -------------------------------------------------------------------------------------*/

    /*------------------------------------------------------------------------------------
                                    Exported Functions
        -------------------------------------------------------------------------------------*/
    void adc_demo(void);
    void adc_channelswitch_sw_demo(void);
    void adc_channelswitch_hw_demo(void);
    void mic_pga_adc_demo(void);
    void ADC_channelswitch_hw_Intr_Callback(void);
    void ADC_channelswitch_sw_Intr_Callback(void);

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */
