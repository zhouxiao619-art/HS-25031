/*!
 * \file      xc_drv_spi_dma.h
 *
 * \brief     The header of xc_drv_spi_dma.c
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

#ifndef	__XC_DRV_SPI_DMA_H_
#define	__XC_DRV_SPI_DMA_H_

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "xc6xxx.h"
#include "xc_drv_flash.h"
/*------------------------------------------------------------------------------------
                                       Macros
 -------------------------------------------------------------------------------------*/
#define SPI1_BASE_OFFSET               0x1000
#define SPI2_BASE_OFFSET               0x1800

#define SSIx_DATA_OFFSET               0x60

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
void xc_spi_dma_deinit(uint8_t spi_idx);

void xc_spi_dma_read_data(uint8_t spi_idx, uint8_t *data, uint16_t size);
void xc_spi_dma_write_data(uint8_t spi_idx, uint8_t *data, uint16_t size);
void xc_spi_dma_write_and_read_data(uint8_t spi_idx, 
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);
void xc_spi_dma_read_and_write_data(uint8_t spi_idx, 
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);

void xc_spi_dma_flash_power_down(uint8_t spi_idx);
void xc_spi_dma_flash_wakeup(uint8_t spi_idx);
void xc_spi_dma_flash_wait_busy(uint8_t spi_idx);
void xc_spi_dma_flash_erase_sector(uint8_t spi_idx, uint32_t Dst_Addr);
void xc_spi_dma_flash_erase_page(uint8_t spi_idx, uint32_t Dst_Addr);
void xc_spi_dma_flash_write_page(uint8_t spi_idx, uint32_t WriteAddr, uint8_t *data, uint16_t size);
void xc_spi_dma_flash_read_page(uint8_t spi_idx, uint32_t ReadAddr, uint8_t *data, uint16_t size);
void xc_spi_dma_flash_rdid(uint8_t spi_idx, uint8_t *rdid);
void xc_spi_dma_flash_ruid(uint8_t spi_idx, uint8_t *ruid);

eXC_RESULT xc_spi_dma_flash_write(uint8_t spi_idx, uint32_t addr, uint8_t *buff, uint16_t size);
eXC_RESULT xc_spi_dma_flash_read(uint8_t spi_idx, uint32_t addr, uint8_t *buff, uint16_t size);

#endif  /* __XC_DRV_SPI_DMA_H_ */

