/*!
 * \file      rf_2_4g.h
 *
 * \brief     The head file of rf_2_4g.c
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
#ifndef __XC6XXX_RF_SINGLE_H__
#define __XC6XXX_RF_SINGLE_H__

#ifdef __cplusplus
extern "C" {
#endif
    
/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xc6xxx.h"
#include "xc6xxx_rf_2_4g.h"
#include "rf_single_config.h"

/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
void rf_single_init(void);
    
#ifdef __cplusplus
}
#endif

#endif /* __XC6XXX_RF_SINGLE_H__ */


