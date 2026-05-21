/*!
 * \file      msc_flash.c
 *
 * \brief     Target fatfs flash implementation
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
#include "usbd_msc_flash.h"

/*------------------------------------------------------------------------------------
                                          Local Variables
 ------------------------------------------------------------------------------------*/
uint8_t spim_init = false;

#define FLASH_SECTOR_ALIGN(address)                                            \
    ((uint32_t)(address) & ~(FAT_FLASH_SECTOR_SIZE - 1))

#define FLASH_SECTOR_OFFSET(address)                                           \
    ((uint32_t)(address) & (FAT_FLASH_SECTOR_SIZE - 1))

/*------------------------------------------------------------------------------------
                                            Functions
 ------------------------------------------------------------------------------------*/


/**
 * @brief       FatFs flash read id
 * @param       void
 * @retval      uint32_t - id
 */
uint32_t Fat_Flash_ReadID(void)
{
    uint32_t id = 0;

    xc_fmc_spi_flash_rdid((uint8_t *)&id);
    DEBUG("read id :0x%08x\r\n", id);
    return id;
}

/**
 * @brief       FatFs flash chip erase
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_ChipErase(void)
{
    uint32_t offset_cnt = (FAT_FLASH_END_ADDR - FAT_FLASH_START_ADDR + 1) / FAT_FLASH_SECTOR_SIZE;

    for (uint32_t i = 0; i < offset_cnt; i++) {
        xc_fmc_spi_flash_erase_sector(FAT_FLASH_START_ADDR + i * FAT_FLASH_SECTOR_SIZE);
    }

    return true;
}

/**
 * @brief       FatFs flash sector erase
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_SectorErase(uint32_t address)
{
    xc_fmc_spi_flash_erase_sector(address);

    return true;
}

/**
 * @brief       FatFs flash write data
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_WriteData(uint32_t address, uint8_t *buffer, uint16_t length)
{
    uint16_t writeLen, pageOff;

    while (length > 0) {

        pageOff  = FLASH_PAGE_SIZE - (address % FLASH_PAGE_SIZE);
        writeLen = length > pageOff ? pageOff : length;

        xc_fmc_spi_flash_write(address, buffer, writeLen);

        length  -= writeLen;
        address += writeLen;
        buffer  += writeLen;
    }

    return true;
}

/**
 * @brief       FatFs flash read data
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_ReadData(uint32_t address, uint8_t *buffer, uint16_t length)
{
    xc_fmc_spi_flash_read(address, buffer, length);

    return true;
}

/**
 * @brief       FatFs flash data are write in units of 512 bytes
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_Write_512B(uint32_t address, uint8_t count, uint8_t *data)
{
    uint32_t write_addr;
    uint32_t size;
    
    write_addr = address + FAT_FLASH_START_ADDR;
    size =  count * DISK_UNIT_SIZE;
    
    if(write_addr >= FAT_FLASH_END_ADDR)
    {
        return false;
    }
    
    xc_fmc_spi_flash_write(write_addr, data, size);
    
    return true;
}

/**
 * @brief       FatFs flash data are read in units of 512 bytes
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_Read_512B(uint32_t address, uint8_t count, uint8_t *data)
{
    uint32_t read_addr;
    uint32_t size;
    
    read_addr = address + FAT_FLASH_START_ADDR;
    size =  count * DISK_UNIT_SIZE;
    
    if (read_addr >= FAT_FLASH_END_ADDR)
        return false;
    
    xc_fmc_spi_flash_read(read_addr, data, size);
    
    return true;
}

/*----------------------------- Disk Map -----------------------------------*/
/**
 * @brief       Disk init
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_Init(void)
{
    //xc_fmc_spi_init_oprt();
    return true;
}

/**
 * @brief       Disk erase
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_Erase(void)
{
    if (true == Fat_Flash_ChipErase())
        return true;

    return false;
}

/**
 * @brief       Disk unit size
 * @param       void
 * @retval      uint16_t - size
 */
uint16_t Disk_UnitSize(void) 
{
    return DISK_UNIT_SIZE; 
}

/**
 * @brief       Disk unit count
 * @param       void
 * @retval      uint32_t - count
 */
uint32_t Disk_UnitCount(void)
{
    uint32_t count = 0;

    count = (FAT_FLASH_END_ADDR - FAT_FLASH_START_ADDR + 1) / DISK_UNIT_SIZE;

    return count;
}

/**
 * @brief       Disk unit data read
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_UnitRead(uint32_t unitAddr, uint16_t unitCount, uint8_t *data)
{
    if (true != Fat_Flash_Read_512B(unitAddr * DISK_UNIT_SIZE, unitCount, data))
    {
        return false;
    }
    return true;
}

/**
 * @brief       Disk unit data write
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_UnitWrite(uint32_t unitAddr, uint16_t unitCount, uint8_t *data)
{
    if (true != Fat_Flash_Write_512B(unitAddr * DISK_UNIT_SIZE, unitCount, data))
    {
        return false;
    }

    return true;
}
/*--------------------------------------------------------------------------*/
