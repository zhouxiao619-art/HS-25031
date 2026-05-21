#include "xc_main.h"
#include "xc_head.h"

#include "rf.h"

const uint8_t DEFAULT_BLE_MAC[6] = {0x90, 0xEB, 0x48, 0x00, 0x00, 0x01};
const uint8_t DEFAULT_SLAVE_MAC[6] = {0x11, 0x12, 0x13, 0x14, 0x15, 0x16};

#if CONFIG_SUPPORT_CONFIG_FILE
XC_CONFIG_DATA g_config_file __attribute__ ((aligned(4)));
const XC_CONFIG_DATA g_config_file_default __attribute__ ((aligned(4))) = {
#else
const XC_CONFIG_DATA g_config_file __attribute__ ((aligned(4))) = {
#endif
	.magicflag = CONFIG_MAGIC_FLAG,
	.debug_level = 0,
	.mac = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	.ble_name = "XinChip_AT",
	.adver_type = 0,
	.adver_channel = 0x07,
	.adver_data = {0x05, 0xFE, 0x01, 0x02, 0x03, 0x04},
	.adver_data_len = 0,
	.adver_min = 800,
	.adver_max = 800,
	.conn_min = 16,
	.conn_max = 32,
	.conn_latency = 0,
	.supervisionTO = 200,
	.uuid_server = {0xFF, 0xF0},
	.uuid_read = {0xFF, 0xF1},
	.uuid_write = {0xFF, 0xF2},
	.sleep_info = 0,
	.txpower = 7,
	.baudrate = 115200,
	.uart_send_delay = 0,
	.reserved = {0, 0, 0, 0, 0, 0},
    .slave_mac = {0,0,0,0,0,0},
    .con_sta = 0,
    .scan_mac = {0,0,0,0,0,0},
	.crc8 = 0,
};

uint32_t xc_config_get_tx_power(void)
{
	int8_t power = g_config_file.txpower;

	if (power <= -10)
		return TRANS_POWER_NEGTIVE_8_9_DBM;
	else if (power <= -3)
		return TRANS_POWER_NEGTIVE_2_7_DBM;
	else if (power <= -1)
		return TRANS_POWER_0_5DBM;
	else if (power <= 0)
		return TRANS_POWER_0_6DBM;
	else if (power <= 1)
		return TRANS_POWER_2_85DBM;
	else if (power <= 2)
		return TRANS_POWER_2_9DBM;
	else if (power <= 4)
		return TRANS_POWER_4_68DBM;
	/*else if (power <= -1)
		return TRANS_POWER_4_6DBM;*/
	else if (power <= 6)
		return TRANS_POWER_6_1DBM;
	else if (power <= 7)
		return TRANS_POWER_7_3DBM;
	else if (power <= 8)
		return TRANS_POWER_8_3DBM;
	else if (power <= 9)
		return TRANS_POWER_9_2DBM;
	else if (power <= 12)
		return TRANS_POWER_13_06DBM;
	/*else if (power <= 12)
		return TRANS_POWER_13_05DBM;*/
	else
		return TRANS_POWER_13_35DBM;
}

#if CONFIG_SUPPORT_CONFIG_FILE
static uint8_t crc8(uint8_t *ptr, int len)
{
	uint8_t crc = 0;
	uint8_t i, data;

	while(len--)
	{
		data = (*ptr)&0xFF;
		crc ^= data;
		for(i = 0;i < 8;i++)
		{
			if(crc & 0x01)
			{
			crc = (crc >> 1) ^ 0x8C;
			}
			else
				crc >>= 1;
		}
		ptr++;	
	}
    return crc;
}
#endif

int xc_config_direct_save(void)
{
	extern uint8_t g_uart_do_save;
	extern uint8_t g_uart_after_save;
	extern uint32_t g_uart_save_time;
	if (g_uart_do_save != 0)
		return -1;
	else
	{
		xc_config_save(CONFIG_ERASE_FLAG);
		g_uart_do_save = 1;
		g_uart_after_save = 1;
		g_uart_save_time = xc_sys_get_time();
		return XC_SUCCESS;
	}
}

void xc_config_save(int flag)
{
	(void)flag;
#if CONFIG_SUPPORT_CONFIG_FILE
	g_config_file.crc8 = crc8((uint8_t *)&g_config_file, sizeof(XC_CONFIG_DATA) - 1);
#if CONFIG_SUPPORT_FLASH
	if (flag&CONFIG_ERASE_FLAG)
		xc_flash_erase_page(FLASH_ADDR_CONFIG);
	if (flag&CONFIG_WRITE_FLAG)
		xc_flash_write(FLASH_ADDR_CONFIG, (void *)&g_config_file, sizeof(XC_CONFIG_DATA));
#endif
#endif
}

void xc_config_clean(void)
{
#if CONFIG_SUPPORT_CONFIG_FILE
	uint8_t mac[6] = {0, 0, 0, 0, 0, 0};
	uint8_t crc = 0;

	crc = crc8((uint8_t *)&g_config_file, sizeof(XC_CONFIG_DATA) - 1);
	if (g_config_file.magicflag == CONFIG_MAGIC_FLAG && crc == g_config_file.crc8)
		memcpy(mac, g_config_file.mac, 6);
	memcpy(&g_config_file, &g_config_file_default, sizeof(XC_CONFIG_DATA));
	memcpy(g_config_file.mac, mac, 6);
#endif
}

int xc_config_init(void)
{
#if CONFIG_SUPPORT_CONFIG_FILE
	uint8_t crc = 0;

#if CONFIG_SUPPORT_FLASH
	xc_flash_read(FLASH_ADDR_CONFIG, (void *)&g_config_file, sizeof(XC_CONFIG_DATA));
#endif

    
	crc = crc8((uint8_t *)&g_config_file, sizeof(XC_CONFIG_DATA) - 1);
    
    
	if (g_config_file.magicflag != CONFIG_MAGIC_FLAG || crc != g_config_file.crc8)
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		memcpy(&g_config_file, &g_config_file_default, sizeof(XC_CONFIG_DATA));
#endif
		xc_debug("config is invalid!\r\n");
	}
#endif

	return XC_SUCCESS;
}

