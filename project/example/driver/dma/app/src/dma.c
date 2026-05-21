/*!
 * \file      dma.c
 *
 * \brief     Target dma implementation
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
#include "dma.h"
#include "xc_drv_dma.h"

/*------------------------------------------------------------------------------------
	                                     Macros
 -------------------------------------------------------------------------------------*/
// Source memory location
#define SRC_MEMORY_BASE          (0x10006400)
#define SRC_MEMORY_TOP           (0x100067ff)

// Destination memory location
#define DST_MEMORY_BASE          (0x10007800)
#define DST_MEMORY_TOP           (0x10007bff)

/*------------------------------------------------------------------------------------
	                                 Local Variables
 -------------------------------------------------------------------------------------*/
static volatile bool tfr_flag;
static volatile bool err_flag;

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                 Func Prototype
 -------------------------------------------------------------------------------------*/
 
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
void finish_callback(uint8_t eCode)
{
    tfr_flag = true;
}

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void err_callback(uint8_t eCode)
{
    // -------
    // This function is called by the IRQ handler.
    // We use this function to deal with interrupts that the DMA
    // driver is unable to cater for (these are application
    // specific). All of the interrupts handled by this function
    // are cleared by the DMA driver, so there's no need to clear here.
    // -------

    // Check the source of the interrupt

    if(eCode == DMA_IRQ_ERR) {
        // Just inform the application that this interrupt has occured.
        err_flag = true;
    }
}

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void dma_mem2mem_finish(void)
{
    while(tfr_flag == false) { 
        if(err_flag == true) {
            // Wasn't expecting this !!
            DEBUG("\nERROR: Recieved an err interrupt\n");
        }
    }
}

/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void dma_memory(void)
{
    uint32_t *address;
    uint8_t errorCode = DMA_OK, chIndex;
    DMA_Chx_Cfg_t ch_cfg;

    DEBUG("__DMA_MEMORY__\n");
    
    xc_dma_init( );
    NVIC_EnableIRQ(DMA_IRQn);

    address = (uint32_t *) SRC_MEMORY_BASE;
    while(address <= (uint32_t *) SRC_MEMORY_TOP) {
        *(address) = (uint32_t) address;
		DEBUG("SrcAddr0x%04x, val: 0x%04x\n", address, *(address));
        address++;
    }

    address = (uint32_t *) DST_MEMORY_BASE;
    while(address <= (uint32_t *) DST_MEMORY_TOP) {
        *(address) = (uint32_t) 0x0;
		DEBUG("DstVal: 0x%04x\n", *(address));
        address++;
    }

    chIndex = xc_dma_get_channel_index(DMA_CHANNEL0);
    // Enable the interrupts on Channel zero
    errorCode = xc_dma_enable_channel_irq(DMA_CHANNEL0);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to enable channel %d interrupts\n",
              chIndex);
    }

    ch_cfg.sar = (uint32_t) SRC_MEMORY_BASE;
    ch_cfg.dar = (uint32_t) DST_MEMORY_BASE;

    ch_cfg.ctl_src_msize = DMA_MSIZE_1;
    ch_cfg.ctl_dst_msize = DMA_MSIZE_1;

    ch_cfg.ctl_sinc = DMA_ADDR_INCREMENT;
    ch_cfg.ctl_dinc = DMA_ADDR_INCREMENT;

    ch_cfg.ctl_src_tr_width = DMA_TRANS_WIDTH_32;
    ch_cfg.ctl_dst_tr_width = DMA_TRANS_WIDTH_32;

    ch_cfg.ctl_block_ts = (SRC_MEMORY_TOP - SRC_MEMORY_BASE + 1);

    ch_cfg.ctl_tt_fc = DMA_MEM2MEM_DMA;

    // Now we can intialise the channel configuration structure for
    // DMA channel 0 by loading the structure members with the
    // contents of the DMAC's channel 0 registers.
    errorCode = xc_dma_set_channel_config(DMA_CHANNEL0, &ch_cfg);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to initialise configuration\n");
    }

    xc_dma_set_listener(DMA_CHANNEL0, err_callback);

    xc_dma_enable( );

    errorCode = xc_dma_start_transfer(DMA_CHANNEL0, finish_callback);
    if(errorCode != 0) {
        DEBUG("\nERROR: Failed to begin the interrupt transfer\n");
    }

    dma_mem2mem_finish( );

    xc_dma_disable( );
    
    DEBUG("DMA Memory data transfer over: \n");
    address = (uint32_t *) DST_MEMORY_BASE;
    while(address <= (uint32_t *) DST_MEMORY_TOP) {
		DEBUG("Rd_DstVal: 0x%04x\n", *(address));
        address++;
    }
}
