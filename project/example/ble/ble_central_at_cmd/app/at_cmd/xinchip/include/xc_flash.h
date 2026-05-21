#ifndef _XC_FLASH_H_
#define _XC_FLASH_H_

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief Flash address definition.
 */
#define FLASH_ADDR_AUTH            0x1E000
#define FLASH_ADDR_CONFIG          0x1F000


/**
 * @brief Initialize flash.
 *
 * @return XC_SUCCESS if successful.
 */
int xc_flash_init(void);

/**
 * @brief Read data from flash.
 *
 * @param addr - the address of flash, start from 0.
 * @param data - a pointer to data.
 * @param len - the length of data.
 *
 * @return the length of read success.
 */
int xc_flash_read(uint32_t addr, void *data, int len);

/**
 * @brief Write data to flash.
 *
 * @param addr - the address of flash, start from 0.
 * @param data - a pointer to data.
 * @param len - the length of data.
 *
 * @return the length of write success.
 */
int xc_flash_write(uint32_t addr, void *data, int len);

/**
 * @brief Erase 4K flash.
 *
 * @param addr - the address of flash, start from 0.
 *
 * @return XC_SUCCESS if successful.
 */
int xc_flash_erase_page(uint32_t addr);

/**
 * @brief Check if flash operation finished.
 *
 * @return TRUE if finished.
 */
int xc_flash_operation_is_finish(void);

/**
 * @brief Get flash ruid.
 *
 *  @param ruid - the ruid of flash.
 * 
 * @return XC_SUCCESS if successful.
 */
int xc_flash_get_ruid(uint8_t *ruid);


#ifdef __cplusplus
}
#endif

#endif/* _XC_FLASH_H_ */

