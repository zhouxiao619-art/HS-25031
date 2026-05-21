/*!
 * \file      i2c_master.c
 *
 * \brief     Target i2c master implementation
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
#include "i2c_master.h"
#include "xc_drv_i2c.h"

/*------------------------------------------------------------------------------------
                                            Macros
 -------------------------------------------------------------------------------------*/
#define I2C_SLAVE_ADDR 0x50
/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/

void i2c_master_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buff, uint16_t size)
{
    for (int i = 0; i < size; i++) {
        xc_i2c_write_block(dev_addr, &reg_addr, 1, I2C_DATA_CMD_RESTART_RESET, I2C_DATA_CMD_STOP_RESET);

        xc_i2c_read_block(dev_addr, &buff[i], 1, I2C_DATA_CMD_RESTART_RESET, I2C_DATA_CMD_STOP_SET);
    }
}

void i2c_master_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buff, uint16_t size)
{
    for (int i = 0; i < size; i++) {

        xc_i2c_write_block(dev_addr, &reg_addr, 1, I2C_DATA_CMD_RESTART_SET, I2C_DATA_CMD_STOP_RESET);

        xc_i2c_write_block(dev_addr, &buff[i], 1, I2C_DATA_CMD_RESTART_RESET, I2C_DATA_CMD_STOP_SET);
    }
}

/**
 * @brief       i2c_master_demo
 * @details
 * @param       void
 * @retval      void
 */
void i2c_master_demo(void)
{
    DEBUG("i2c_master_test \n");
    uint8_t txbuff[30];
    uint8_t rxbuff[30];
    uint8_t reg_addr[30];

    I2C_InitCfg_t i2c_cfg   = {0};
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;

    gpio_cfg.Pin            = GPIO_3;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel         = I2C_SCL;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin    = GPIO_4;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    gpio_cfg.FunSel = I2C_SDA;
    xc_gpio_init(&gpio_cfg);

    i2c_cfg.I2C_ClockSpeed = I2C_CLOCK_SPEED_400K;
    i2c_cfg.I2C_Mode       = I2C_MODE_MASTER;
    i2c_cfg.I2C_SlaveAddr  = I2C_SLAVE_ADDR;

    xc_i2c_init(&i2c_cfg);

    for (int i = 0; i < sizeof(txbuff); i++) {
        txbuff[i]   = 4 + i;
        reg_addr[i] = 4 + i;
    }

    for (int i = 0; i < sizeof(txbuff); i++) {
        i2c_master_write(I2C_SLAVE_ADDR, reg_addr[i], &txbuff[i], 1);

        i2c_master_read(I2C_SLAVE_ADDR, reg_addr[i], &rxbuff[i], 1);
    }

    DEBUG("reve:");
    for (int i = 0; i < sizeof(rxbuff); i++) {
        DEBUG("%d-", rxbuff[i]);
    }
    DEBUG("\n");
}
