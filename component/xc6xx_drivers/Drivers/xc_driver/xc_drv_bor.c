/*!
 * \file      xc6xxx_hal_bor.c
 *
 * \brief     Target xc6xxx hal bor implementation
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
#include "xc_drv_bor.h"
#include "xc_drv_wdt.h"
#if (BOR_ON)
/*------------------------------------------------------------------------------------
                                    Local Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                    Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                    Functions
-------------------------------------------------------------------------------------*/

void xc_bor_init(Bor_InitCfg_t *bor_cfg)
{
    cprao_aon_bor_ctr_reg0__bor_ctrl__setf((uint8_t)bor_cfg->rst_volt);
    #if (!defined(BOR_VERSION_IS_V2) && !defined(XC62XX))
    cprao_aon_bor_ctr_reg0__bor_rstn_mask__setf(1);
    cprao_aon_bor_ctr_reg0__bor_intr_mask__setf(0);
    NVIC_EnableIRQ(MPU_IRQn);
    #else
    cprao_aon_bor_ctr_reg0__bor_rstn_mask__setf(0);
    if (bor_cfg->mode == BOR_MODE_INTRST)
    {
        cprao_aon_bor_ctr_reg0__bor_intr_mask__setf(0);
        NVIC_EnableIRQ(MPU_IRQn);
    }
    else
    {
        cprao_aon_bor_ctr_reg0__bor_intr_mask__setf(1);
        NVIC_DisableIRQ(MPU_IRQn);
    }
    #endif // #if (!defined(BOR_VERSION_IS_V2) && !defined(XC62XX))
}

__RAM_CODE void MPU_Handler(void)
{
    #if (!defined(BOR_VERSION_IS_V2) && !defined(XC62XX))
    xc_pwr_rom_on();
    #if (USE_ROM_FLASH)
    FMC_SPI_Flash_WakeUp();
    #else // (USE_ROM_FLASH)
    xc_fmc_spi_flash_wake_up();
    #endif // USE_ROM_FLASH

    cprao_aon_slp_pd_mask_set(0x001);
    #if XTAL_32K
    cprao_aon_ctl_clk32k_set(0x109);
    #endif // XTAL_32K

    WDT_InitCfg_t wdt_cfg = {
        .WorkMode    = WDT_WORK_MODE0,
        .ReloadValue = WDT_CLK_32M_RESET_MODE0_4096US,
        .PclkSel     = WDT_WORK_32M,
    };

    // xc_wdt_init
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(ENABLE);
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_ENABLE);
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_DISABLE);

    /*
    SYS_DISABLE | M0_ENABLE :    SYS RST, for low-power reset or quick system reset;
    SYS_ENABLE  | M0_DISABLE:    M0 RST,  only for m0 reset;
    SYS_DISABLE | M0_DISABLE:    M0 RST,  m0 reset and low-power reset;
    */
    cpr_rstctl_wdtrst_mask_set((WDT_SYS_RSTN_MASK_DISABLE | WDT_M0_RSTN_MASK_ENABLE));
    cpr_lp_ctl__wdt_pclk_sel__setf(wdt_cfg.PclkSel);
    cpr_lp_ctl__wdt_tclk_en__setf(ENABLE);

    wdt_cr__wdt_rmod__setf(wdt_cfg.WorkMode);
    wdt_torr__wdt_top__setf(wdt_cfg.ReloadValue);

    // xc_wdt_start();
    wdt_cr__wdt_rpl__setf(WDT_CR_RPL_16PCLK);
    wdt_cr__wdt_en__setf(ENABLE);
    wdt_crr__setf(WDT_CRR_CRR_ENABLE);
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(DISABLE);
    #endif // #if (!defined(BOR_VERSION_IS_V2) && !defined(XC62XX))

    while (1);
}

#endif //(BOR_ON)
