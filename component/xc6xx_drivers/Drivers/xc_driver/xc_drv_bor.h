/*!
 * \file      xc6xxx_hal_bor.h
 *
 * \brief     The header of xc6xxx_hal_bor.c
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
#ifndef __XC_DRV_BOR_H_
#define __XC_DRV_BOR_H_

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xc6xxx.h"

/*------------------------------------------------------------------------------------
                                            TypeDef
 -------------------------------------------------------------------------------------*/

typedef enum
{
    #if (defined(BOR_VERSION_IS_V2) || defined(XC62XX))
    BOR_MODE_DIRECTRST, // Direct reset (no interrupt, reset immediately)
    #endif
    BOR_MODE_INTRST     // Interrupt-triggered reset (trigger interrupt first, then reset)
} Bor_WorkModeTypeDef;

typedef enum // The actual reset voltage fluctuates up and down.
{
    BOR_RST_VOLT_1_76V = 1,
    BOR_RST_VOLT_1_89V,
    BOR_RST_VOLT_2V,
    BOR_RST_VOLT_2_2V,
    BOR_RST_VOLT_2_4V,
    BOR_RST_VOLT_2_6V,
    BOR_RST_VOLT_2_9V,
} Bor_RstVoltageTypeDef;

typedef struct
{
    Bor_RstVoltageTypeDef rst_volt;
    Bor_WorkModeTypeDef mode;
} Bor_InitCfg_t;
/*------------------------------------------------------------------------------------
                                        Inline Functions
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/

void xc_bor_init(Bor_InitCfg_t *bor_cfg);

#endif /* __XC6xxx_HAL_BOR_H_ */
