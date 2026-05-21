/*!
 * \file      spi_master.c
 *
 * \brief     Target spi master device implementation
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
#include "spi_master.h"
#include "xc_drv_spi.h"

/*------------------------------------------------------------------------------------
                                            Macros
 -------------------------------------------------------------------------------------*/
#define MS_NODMA_BUFFER_LEN 16U
/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief       spi_master_demo
 * @details
 * @param       void
 * @retval      void
 */
void spi_master_demo(void)
{
    DEBUG("__SPI_MASTER_DEMO__\r");

    SPI_InitCfg_t spi_cfg   = {0};
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel         = SSI1_CLK;
    gpio_cfg.Int            = NOT_INT;
    gpio_cfg.Pull           = GPIO_PULLDOWN;
    gpio_cfg.Pin            = GPIO_5;

    xc_gpio_init(&gpio_cfg);

    gpio_cfg.FunSel = SSI1_SSN;
    gpio_cfg.Pin    = GPIO_15;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.FunSel = SSI1_TX;
    gpio_cfg.Pin    = GPIO_16;
    xc_gpio_init(&gpio_cfg);

	gpio_cfg.Dir    = GPIO_DIR_INPUT;
    gpio_cfg.FunSel = SSI1_RX;
    gpio_cfg.Pin    = GPIO_17;
    xc_gpio_init(&gpio_cfg);

    spi_cfg.Mode              = SPI_MODE_MASTER;
    spi_cfg.DataSize          = SSI_CTRL0_DFS_LEN_8BIT;
    spi_cfg.Direction         = SSI_CTRL0_TMOD_WR;
    spi_cfg.BaudRatePrescaler = SSI_BAUD_DIV_8;
    spi_cfg.CLKPolarity       = SSI_CTRL0_SCPOL_LOW;
    spi_cfg.CLKPhase          = SSI_CTRL0_SCPHA_TRAIL;
    spi_cfg.FirstBit          = SPI_FirstBit_MSB;

    uint8_t spi_handle        = SPI1_IDX;

    xc_spi_init(spi_handle, &spi_cfg);

    uint8_t txbuff[MS_NODMA_BUFFER_LEN];
    uint8_t rxbuff[MS_NODMA_BUFFER_LEN];

    xc_spi_rxftl_fifo_set(spi_handle, SSI_RXFTL_FIFO_7);
    xc_spi_enable_it(spi_handle, SSI_IE_RXFIE_ENABLE);

    DEBUG("Write buffer: \n");
    memset((uint8_t *)txbuff, 0xaa, sizeof(txbuff));
    for (int i = 0; i < sizeof(txbuff); i++) {
        PRINT("%02x ", txbuff[i]);
    }
    PRINT("\n");

    xc_spi_write_and_read_data(spi_handle, (uint8_t *)txbuff, sizeof(txbuff),
                            (uint8_t *)rxbuff, sizeof(rxbuff));

    DEBUG("Read buffer:\n");
    for (int i = 0; i < sizeof(rxbuff); i++) {
        PRINT("%02x ", rxbuff[i]);
    }
    PRINT("\n");

    DEBUG("__SPI_END__\n");
	
	delay_ms(1000);//wait slave device into recieve status

    DEBUG("Write buffer: \n");
    memset((uint8_t *)txbuff, 0x55, sizeof(txbuff));
    for (int i = 0; i < sizeof(txbuff); i++) {
        PRINT("%02x ", txbuff[i]);
    }
    PRINT("\n");

    xc_spi_write_and_read_data(spi_handle, (uint8_t *)txbuff, sizeof(txbuff),
                            (uint8_t *)rxbuff, sizeof(rxbuff));

    DEBUG("Read buffer:\n");
    for (int i = 0; i < sizeof(rxbuff); i++) {
        PRINT("%02x ", rxbuff[i]);
    }
    PRINT("\n");
    DEBUG("__SPI_END2__\n");
}
