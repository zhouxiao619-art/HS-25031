#include "xc_main.h"
#include "xc_head.h"

#include "xc6xxx.h"
#include "xc_drv_fmc_spi.h"

#define FLASH_AT_SECTOR_SIZE (4 * 1024)
#define FLASH_PROTECT_START (0 * 1024)
#define FLASH_PROTECT_SIZE (32 * 1024)

#define FLASH_OPER_UNIT (256)

typedef enum
{
	FLASH_OP_IDLE = 0,
	FLASH_OP_WAIT_WRITE,
	FLASH_OP_WAIT_ERASE
} flash_op;

static flash_op g_flash_operation_state = FLASH_OP_IDLE;
static uint32_t g_flash_operation_addr = 0;
static uint8_t *g_flash_operation_buffer = NULL;
static int g_flash_operation_len = 0;

static int flash_check(uint32_t addr, int len)
{
	if (addr < FLASH_PROTECT_START + FLASH_PROTECT_SIZE)
		return 1;
	if (addr + len > FLASH_PROTECT_START && addr + len < FLASH_PROTECT_START + FLASH_PROTECT_SIZE)
		return 1;
	return 0;
}

int xc_flash_read(uint32_t addr, void *data, int len)
{
#if CONFIG_SUPPORT_FLASH
	xc_fmc_spi_flash_read(addr, data, len);
	return len;
#else
	return -1;
#endif
}

int xc_flash_write(uint32_t addr, void *data, int len)
{
#if CONFIG_SUPPORT_FLASH
	if (flash_check(addr, FLASH_AT_SECTOR_SIZE))
		return -1;

	if (g_flash_operation_state != FLASH_OP_IDLE)
		return -1;

	if (xc_ble_is_start())
	{
		g_flash_operation_addr = addr;
		g_flash_operation_buffer = data;
		g_flash_operation_len = len;
		g_flash_operation_state = FLASH_OP_WAIT_WRITE;
	}
	else
	{
		GLOBAL_INT_DISABLE();
		// xc_fmc_spi_flash_write(addr, data, len);
		FMC_SPI_FlashWrite(addr, data, len);
		GLOBAL_INT_RESTORE();
	}

	return 0;
#else
	return -1;
#endif
}

int xc_flash_erase_page(uint32_t addr)
{
#if CONFIG_SUPPORT_FLASH
	if ((addr & 0xFFFFF000) != addr)
		return -1;
	if (flash_check(addr, FLASH_AT_SECTOR_SIZE))
		return -1;

	if (g_flash_operation_state != FLASH_OP_IDLE)
		return -1;

	if (xc_ble_is_start())
	{
		g_flash_operation_addr = addr;
		g_flash_operation_state = FLASH_OP_WAIT_ERASE;
	}
	else
	{
		GLOBAL_INT_DISABLE();
		xc_fmc_spi_flash_erase_sector(addr);
		GLOBAL_INT_RESTORE();
	}

	return 0;
#else
	return -1;
#endif
}

int xc_flash_operation_is_finish(void)
{
	if (g_flash_operation_state == FLASH_OP_IDLE)
		return 1;
	else
		return 0;
}

int xc_flash_handle(void)
{
	if (g_flash_operation_state == FLASH_OP_WAIT_WRITE)
	{
		GLOBAL_INT_DISABLE();
		// xc_fmc_spi_flash_write(g_flash_operation_addr, g_flash_operation_buffer, g_flash_operation_len);
		FMC_SPI_FlashWrite(g_flash_operation_addr, g_flash_operation_buffer, g_flash_operation_len);
		GLOBAL_INT_RESTORE();
		g_flash_operation_state = FLASH_OP_IDLE;
	}
	else if (g_flash_operation_state == FLASH_OP_WAIT_ERASE)
	{
		GLOBAL_INT_DISABLE();
		xc_fmc_spi_flash_erase_sector(g_flash_operation_addr);
		GLOBAL_INT_RESTORE();
		g_flash_operation_state = FLASH_OP_IDLE;
	}

	return 0;
}

int xc_flash_init(void)
{
	return XC_SUCCESS;
}

int xc_flash_get_ruid(uint8_t *ruid)
{
	if (ruid)
	{
		xc_fmc_spi_flash_ruid(ruid);
		return XC_SUCCESS;
	}

	return -1;
}
