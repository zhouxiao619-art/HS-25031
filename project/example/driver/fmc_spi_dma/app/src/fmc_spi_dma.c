/*!
 * \file      fmc_spi_dma.c
 *
 * \brief     Target fmc spi_dma implementation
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
#include "fmc_spi_dma.h"
#include "xc_drv_fmc_spi.h"
#include "xc_drv_fmc_spi_dma.h"

/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
#define FLASH_MAX_SIZE        256 * 1024
#define FLASH_MAX_PAGE_NUM    (FLASH_MAX_SIZE / FLASH_PAGE_SIZE)
#define FLASH_MAX_SECTOR_NUM  (FLASH_MAX_SIZE / FLASH_SECTOR_SIZE)

#define TEST_BASE_ADDR        0x6400
#define TEST_START_PAGE_IDX   (TEST_BASE_ADDR / FLASH_PAGE_SIZE)
#define TEST_START_SECTOR_IDX (TEST_BASE_ADDR / FLASH_SECTOR_SIZE)

#define TEST_CYCLE_NUM        1u

#define FLASH_ALL_BIT_TEST    0u
/*------------------------------------------------------------------------------------
                                    Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
uint8_t  check_sector_data(uint32_t addr, uint8_t* data)
{
    uint8_t r_data[FLASH_PAGE_SIZE];

    xc_fmc_spi_dma_flash_erase_sector(addr);
    DEBUG("Sector 0x%x Erased.\n", addr);

    for(int i=0;i<FLASH_SECTOR_SIZE/FLASH_PAGE_SIZE;i++){
        xc_fmc_spi_dma_flash_write_page((addr + i*FLASH_PAGE_SIZE), data, FLASH_PAGE_SIZE);
        DEBUG("Page 0x%x has been Written.\n", addr + i*FLASH_PAGE_SIZE);
    }
    for(int i=0;i<FLASH_SECTOR_SIZE/FLASH_PAGE_SIZE;i++){
        xc_fmc_spi_dma_flash_read_page((addr + i*FLASH_PAGE_SIZE) , r_data, FLASH_PAGE_SIZE);

        for (uint16_t j = 0; j < FLASH_PAGE_SIZE; j++) {
            if (r_data[j] != data[j]){
                    DEBUG("line=%d,err,data[%d]=0x%x,rd_data[%d]=0x%x\n",__LINE__,j,data[j],j,r_data[j]);
                    return 0;
            }
        }
    }
    return 1;
}



void fmc_spi_dma_flash_all_bit_test(void)
{
    uint8_t data[FLASH_PAGE_SIZE];
    uint8_t cycle_num = 1;
    
    while (cycle_num <= TEST_CYCLE_NUM) {
        DEBUG("---------------- %d Cycle Start ----------------\n", cycle_num);
        
        for (uint16_t n = TEST_START_SECTOR_IDX; n < FLASH_MAX_SECTOR_NUM; n++) {
            memset(data, 0x55, FLASH_PAGE_SIZE);
            if(check_sector_data(n * FLASH_SECTOR_SIZE, data)){
                DEBUG("--- Sector 0x%x Check Complete ---\n", n * FLASH_SECTOR_SIZE);
            }else{
                DEBUG("--- Sector 0x%x Check error ---\n", n * FLASH_SECTOR_SIZE);
                return;
            }
        }
        DEBUG("********** Code 0x55 Test End **********\n");

        for (uint16_t n = TEST_START_SECTOR_IDX; n < FLASH_MAX_SECTOR_NUM; n++) {
            memset(data, 0xaa, FLASH_PAGE_SIZE);
            if(check_sector_data(n * FLASH_SECTOR_SIZE, data)){
                DEBUG("--- Sector 0x%x Check Complete ---\n", n * FLASH_SECTOR_SIZE);
            }else{
              DEBUG("--- Sector 0x%x Check error ---\n", n * FLASH_SECTOR_SIZE);
                return;
            }
        }
        DEBUG("********** Code 0xAA Test End **********\n");

        for (uint16_t n = TEST_START_SECTOR_IDX; n < FLASH_MAX_SECTOR_NUM; n++) {        
            memset(data, 0x00, FLASH_PAGE_SIZE);
            if(check_sector_data(n * FLASH_SECTOR_SIZE, data)){
                DEBUG("--- Sector 0x%x Check Complete ---\n", n * FLASH_SECTOR_SIZE);
            }else{
                DEBUG("--- Sector 0x%x Check error ---\n", n * FLASH_SECTOR_SIZE);
                return;
            }
        }
        DEBUG("********** Code 0x00 Test End **********\n");

        for (uint16_t n = TEST_START_SECTOR_IDX; n < FLASH_MAX_SECTOR_NUM; n++) {        
            memset(data, 0xFF, FLASH_PAGE_SIZE);
            if(check_sector_data(n * FLASH_SECTOR_SIZE, data)){
                DEBUG("--- Sector 0x%x Check Complete ---\n", n * FLASH_SECTOR_SIZE);
            }else{
                DEBUG("--- Sector 0x%x Check error ---\n", n * FLASH_SECTOR_SIZE);
                return;
            }
        }
        DEBUG("********** Code 0xFF Test End **********\n");

        DEBUG("----------------- %d Cycle End -----------------\n", cycle_num);
        cycle_num++;
    }
}

uint8_t  check_flash_any_addr_len_data(uint32_t addr, uint8_t* w_data, uint8_t* r_data, uint32_t len)
{
    xc_fmc_spi_dma_flash_write(addr, w_data, len);

    memset(r_data, 0xFF, sizeof(r_data));
    xc_fmc_spi_dma_flash_read(addr, r_data, len);

    for (uint16_t i = 0; i < len; i++){
        if(w_data[i] != r_data[i]){
            DEBUG("line=%d,err,data[%d]=0x%x,rd_data[%d]=0x%x\n",__LINE__,i,w_data[i],i,r_data[i]);
            return 0;
        }
    }
    return 1;
}

void fmc_spi_dma_flash_any_addr_test(void)
{
    uint8_t w_data[FLASH_PAGE_SIZE*3];
    uint8_t rd_data[FLASH_PAGE_SIZE*3];
    uint16_t start_addr = 28*1024;
    uint8_t w_pos = 57;
    uint8_t check_data1 = 0x11;
    uint8_t check_data2 = 0x22;
    uint32_t flash_check_any_len = 520;

    uint8_t ret;
    xc_fmc_spi_dma_flash_erase_sector(start_addr);
    memset(w_data, check_data1, sizeof(w_data));
    ret = check_flash_any_addr_len_data(start_addr + w_pos, w_data, rd_data, flash_check_any_len);
    if(ret){
        DEBUG("Flash Read Any Finish1 Right\n"); 
    }else{
        DEBUG("Flash Read Any Finish1 Error\n"); 
    }

    memset(w_data, check_data2, sizeof(w_data));
    ret = check_flash_any_addr_len_data(start_addr, w_data, rd_data, w_pos);
    if(ret){
        DEBUG("Flash Read Any Finish2 Right\n"); 
    }else{
        DEBUG("Flash Read Any Finish2 Error\n"); 
    }

    xc_fmc_spi_dma_flash_read(start_addr, rd_data, flash_check_any_len+w_pos);
    for(int i=0;i<w_pos;i++){
        if(rd_data[i] != check_data2){
            DEBUG("line=%d,err,right data=0x%x,rd_data[%d]=0x%x\n",__LINE__,check_data2,i,rd_data[i]);
            return;
        }
    }
    DEBUG("check start boundary right\n");

    for(int i=w_pos;i<flash_check_any_len+w_pos;i++){
        if(rd_data[i] != check_data1){
            DEBUG("line=%d,err,right data=0x%x,rd_data[%d]=0x%x\n",__LINE__,check_data1,i,rd_data[i]);
            return;
        }
    }
    DEBUG("check end boundary right\n");
}



/**
 ****************************************************************************************
 * @brief 
 *
 * @param[in]
 * @param[in]

 * @return[out]
 *
 ****************************************************************************************
 */
__RAM_CODE void fmc_spi_dma_demo(void)
{
    DEBUG("__FMC_SPI_DMA_DEMO__\n");
    
    xc_fmc_spi_init( );

#if (DMAC_NVIC_ENABLE==1)
    NVIC_EnableIRQ(DMA_IRQn);
#endif
    
    xc_fmc_spi_dma_flash_wake_up();
    DEBUG("__FMC_SPI_FLash_Wakeup__\n");
    
    uint32_t mid = 0;
    xc_fmc_spi_dma_flash_rdid((uint8_t*)&mid);
    DEBUG("Flash RDID: 0x%08x\n", mid);
    
    uint8_t ruid[16];
    xc_fmc_spi_dma_flash_ruid(ruid);
    DEBUG("Flash RUID: ");
    for(int i = 0;i < 16;i++)
    {
        PRINT("%02x ", ruid[i]);
    }
    PRINT("\n");

#if (FLASH_ALL_BIT_TEST == 1)
    fmc_spi_dma_flash_all_bit_test();   
#else    
    fmc_spi_dma_flash_any_addr_test();
#endif
    
}

