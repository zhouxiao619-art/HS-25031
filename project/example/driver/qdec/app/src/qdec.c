/*!
 * \file      qdec.c
 *
 * \brief     Target qdec implementation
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
/*------------------------------------------------------------------------------------
                                    INCLUDE HEADE FILES
--------------------------------------------------------------------------------------*/
#include "qdec.h"
#include "xc_drv_qdec.h"

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void qdec_demo(void)
{
    DEBUG("__QDEC_DEMO__\n");

    DEBUG("0_QDEC_CTL[0x%08x]: %08x\n", &QDEC_CTL_REG, qdec_ctl_get()); 
    Qdec_InitCfg_t qdec_config;
    qdec_config.auto_clr_en          = DISABLE;
    qdec_config.single_sample_rst_en = DISABLE;
    qdec_config.db_filter_en         = ENABLE;
    qdec_config.acc_sample_div       = QDEC_DIVIDE_DIV_32768;
    qdec_config.num_pts_sampled      = QDEC_PTS_NUM_80;
    qdec_config.db_sample_div        = QDEC_DB_SAMP_DIV_32;

    xc_qdec_init(&qdec_config);
    DEBUG("1_QDEC_CTL[0x%08x]: %08x\n", &QDEC_CTL_REG, qdec_ctl_get()); 
    DEBUG("SAMP_CTL[0x%08x]: %08x\n", &QDEC_SAMP_CTL_REG, qdec_samp_ctl_get()); 
    xc_qdec_enable( );
    xc_qdec_start( );
    DEBUG("2_QDEC_CTL[0x%08x]: %08x\n", &QDEC_CTL_REG, qdec_ctl_get()); 
    NVIC_EnableIRQ(QDEC_IRQn); 
}

