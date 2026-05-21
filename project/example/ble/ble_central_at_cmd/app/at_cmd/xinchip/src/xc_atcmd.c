#include "xc_main.h"
#include "xc_head.h"
#include "xc_gap_api.h"
#include <ctype.h>


#define ATCMD_NAME_MAX_SIZE 32

/*typedef struct
{
	const char * name;
	int	(*func)(char *, int, char *, int);
	const char * doc;
} at_cmd_t;*/

static const at_cmd_t g_at_cmds_table[];
static at_rsp_func_t g_at_cmd_rsp_func = NULL;
static task_handle_t g_at_cmd_rst_task;
static uint32_t g_at_cmd_rst_time = 0;
extern const at_cmd_t user_define_at_cmds_table[];


static int at_cmd_help(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	at_cmd_t *p_table;

	if (data_len == 0)
	{
		g_at_cmd_rsp_func("+ok\r\n", strlen("+ok\r\n"));

		p_table = (at_cmd_t *)&user_define_at_cmds_table[0];
		while (p_table->name != NULL && p_table->func != NULL)
		{
			if (p_table->doc && memcmp(p_table->doc, "\r\n", 2) != 0)
			{
				g_at_cmd_rsp_func((uint8_t *)p_table->doc, strlen(p_table->doc));
			}
			p_table++;
		}
		
		p_table = (at_cmd_t *)&g_at_cmds_table[0];
		while (p_table->name != NULL && p_table->func != NULL)
		{
			if (p_table->doc && memcmp(p_table->doc, "\r\n", 2) != 0)
			{
				g_at_cmd_rsp_func((uint8_t *)p_table->doc, strlen(p_table->doc));
			}
			p_table++;
		}
		g_at_cmd_rsp_func("\r\n", strlen("\r\n"));
		return AT_RESULT_NONE;
	}
	else
		return AT_RESULT_WRONG;
}

static void at_rst_task(void)
{
	if (xc_flash_operation_is_finish() && xc_sys_get_time() > g_at_cmd_rst_time)
	{
		xc_sys_reset();
	}
}

static int at_cmd_rst(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		g_at_cmd_rst_time = xc_sys_get_time() + 200;
		xc_task_create(&g_at_cmd_rst_task, at_rst_task);
		return AT_RESULT_OK;
	}
	else
		return AT_RESULT_WRONG;
}

static int at_cmd_baud(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		int baud = atoi(data);
		if (baud == 4800 || baud == 9600 || baud == 19200 || baud == 38400 || baud == 57600 || baud == 115200 || baud == 230400 || baud == 921600)
		{
			g_config_file.baudrate = baud;
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

static int at_cmd_name(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		sprintf(rsp, "=%s", (char *)g_config_file.ble_name);
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		if (data_len < sizeof(g_config_file.ble_name) && data_len + g_config_file.adver_data_len <= 26)
		{
			memset(g_config_file.ble_name, 0, sizeof(g_config_file.ble_name));
			memcpy(g_config_file.ble_name, data, data_len);
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

#if CONFIG_SUPPORT_CONFIG_FILE || CONFIG_SUPPORT_SECUKEY
static int get_number_from_string(char *string, int start_index, int end_index, int base)
{
	int i, num, number = 0;
	char c;

	for (i = start_index; i <= end_index; i++)
	{
		c = string[i];
		if (base == 10)
		{
			if (c >= '0' && c <= '9')
				num = c - '0';
			else
				return -1;
		}
		else if (base == 16)
		{
			if (c >= '0' && c <= '9')
				num = c - '0';
			else if (c >= 'a' && c <= 'f')
				num = c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				num = c - 'A' + 10;
			else
				return -1;
		}
		else
			return -1;
		number = number*base + num;
	}

	return number;
}
#endif

static int at_cmd_adp(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		sprintf(rsp, "=%04d%04d%d%d", g_config_file.adver_min, g_config_file.adver_max, g_config_file.adver_type, g_config_file.adver_channel);
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		if (data_len == 10)
		{
			uint16_t adver_min = (uint16_t)get_number_from_string(data, 0, 3, 10);
			uint16_t adver_max = (uint16_t)get_number_from_string(data, 4, 7, 10);
			uint8_t adver_type = (uint8_t)get_number_from_string(data, 8, 8, 10);
			uint8_t adver_channel = (uint8_t)get_number_from_string(data, 9, 9, 10);
			if (adver_min < 0x0020 || adver_min > adver_max)
				return AT_RESULT_WRONG;
			if (adver_max < adver_min || adver_max > 0x6400)
				return AT_RESULT_WRONG;
			if (adver_type != 0 && adver_type != 1)
				return AT_RESULT_WRONG;
			if (adver_channel <= 0 || adver_channel > 7)
				return AT_RESULT_WRONG;

			g_config_file.adver_min = adver_min;
			g_config_file.adver_max = adver_max;
			g_config_file.adver_type = adver_type;
			g_config_file.adver_channel = adver_channel;
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

static int at_cmd_adv(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	int i;
	if (data_len == 0)
	{
		strcpy(rsp, "=");
		for (i = 0; i < g_config_file.adver_data_len; i++)
			sprintf(rsp+strlen(rsp), "%02X", g_config_file.adver_data[i]);
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		uint8_t adver_data[26];
		int tmp;

		if ((data_len%2 != 0) || (data_len > sizeof(adver_data)*2))
			return AT_RESULT_WRONG;
		for (i = 0; i < data_len/2; i++)
		{
			tmp = get_number_from_string(data, i*2, i*2+1, 16);
			if (tmp < 0)
				return AT_RESULT_WRONG;
			adver_data[i] = (uint8_t)(tmp&0xFF);
		}

		if (i + strlen((char *)g_config_file.ble_name) <= 26)
		{
			memset(g_config_file.adver_data, 0, sizeof(g_config_file.adver_data));
			memcpy(g_config_file.adver_data, adver_data, i);
			g_config_file.adver_data_len = i;
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

static int at_cmd_adval(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		sprintf(rsp, "=%d", 1);
		return AT_RESULT_OK;
	}
	else
	{
		return AT_RESULT_WRONG;
	}
}


static int at_cmd_disc(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		xc_disconnect();
		return AT_RESULT_OK;
	}
	else
		return AT_RESULT_WRONG;
}

static int at_cmd_power(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		sprintf(rsp, "=%d", g_config_file.txpower);
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		int power = atoi(data);
		if (power >= -10 && power <= 13)
		{
			g_config_file.txpower = (int8_t)power;
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

static int at_cmd_mac(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		uint8_t *mac = xc_ble_get_mac(NULL);
		sprintf(rsp, "=%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
		return AT_RESULT_OK;
	}
	else
	{
#if CONFIG_SUPPORT_CONFIG_FILE
		uint8_t mac[6];
		int i, tmp;

		if (data_len == 12)
		{
			for (i = 0; i < 6; i++)
			{
				tmp = get_number_from_string(data, i*2, i*2+1, 16);
				if (tmp < 0)
					return AT_RESULT_WRONG;
				mac[i] = (uint8_t)(tmp&0xFF);
			}
			memcpy(g_config_file.mac, mac, 6);
			return AT_RESULT_OK;
		}
		else if (data_len == 5 && memcmp(data, "erase", 5) == 0)
		{
			memset(g_config_file.mac, 0, 6);
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
#else
		return AT_RESULT_DENY;
#endif
	}
}

static int at_cmd_ver(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		sprintf(rsp, "=V%s", xc_sys_get_sdk_version());
		return AT_RESULT_OK;
	}
	else
		return AT_RESULT_WRONG;
}


static int at_cmd_save(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		extern uint8_t g_uart_do_save;
		extern uint8_t g_uart_after_save;
		extern uint32_t g_uart_save_time;
		if (g_uart_do_save != 0)
			return AT_RESULT_WRONG;
		else
		{
			xc_config_save(CONFIG_ERASE_FLAG);
			g_uart_do_save = 1;
			g_uart_after_save = 1;
			g_uart_save_time = xc_sys_get_time();
			return AT_RESULT_NONE;
		}
	}
	else
		return AT_RESULT_WRONG;
}

static int at_cmd_restore(char *data, int data_len, char *rsp, int rsp_buf_len)
{
	if (data_len == 0)
	{
		extern uint8_t g_uart_do_save;
		extern uint8_t g_uart_after_save;
		extern uint32_t g_uart_save_time;
		if (g_uart_do_save != 0)
			return AT_RESULT_WRONG;
		else
		{
			xc_config_clean();
			xc_config_save(CONFIG_ERASE_FLAG);
			g_uart_do_save = 1;
			g_uart_after_save = 1;
			g_uart_save_time = xc_sys_get_time();
			return AT_RESULT_NONE;
		}
	}
	else
		return AT_RESULT_WRONG;
}

static int at_cmd_conn(char *data, int data_len, char *rsp, int rsp_buf_len)
{
    if (data_len == 0)
	{
		uint8_t *slave_mac = xc_ble_slave_mac(NULL);
		sprintf(rsp, "=%02X%02X%02X%02X%02X%02X", slave_mac[0], slave_mac[1], slave_mac[2], slave_mac[3], slave_mac[4], slave_mac[5]);
		return AT_RESULT_OK;
	}
    else
    {
        uint8_t slave_mac[6];
		int i, tmp;

		if (data_len == 12)
		{
			for (i = 0; i < 6; i++)
			{
				tmp = get_number_from_string(data, i*2, i*2+1, 16);
				if (tmp < 0)
					return AT_RESULT_WRONG;
				slave_mac[i] = (uint8_t)(tmp&0xFF);
                printf("%x  ", slave_mac[i]);
			}
            
            if(memcmp(g_config_file.slave_mac,slave_mac,6) != 0)
            {
                xc_ble_disconnect(0x0, 0x16);
            }
            
			memcpy(g_config_file.slave_mac, slave_mac, 6);
            g_config_file.con_sta = 1;
			return AT_RESULT_OK;
		}
		else if (data_len == 5 && memcmp(data, "erase", 5) == 0)
		{
			memset(g_config_file.slave_mac, 0, 6);
			return AT_RESULT_OK;
		}
		else
			return AT_RESULT_WRONG;
    }
}

static int at_cmd_scan(char *data, int data_len, char *rsp, int rsp_buf_len)
{
    if (data_len == 12)
	{
         uint8_t scan_mac[6];
		int i, tmp;
         for (i = 0; i < 6; i++)
	     {
            tmp = get_number_from_string(data, i*2, i*2+1, 16);
            if (tmp < 0)
                return AT_RESULT_WRONG;
            scan_mac[i] = (uint8_t)(tmp&0xFF);
	    }
         
	    memcpy(g_config_file.scan_mac, scan_mac, 6);
        
        extern uint8_t find_suc; 
        if(find_suc)
        {
            uint8_t *slave_scan_mac = xc_ble_scan_mac(NULL);
            sprintf(rsp, "FInd idx success =%02X%02X%02X%02X%02X%02X", slave_scan_mac[0], slave_scan_mac[1], slave_scan_mac[2], slave_scan_mac[3], slave_scan_mac[4], slave_scan_mac[5]);
        }
		return AT_RESULT_OK;
	}
    else if(data_len == 0)
    {
        {
            uint8_t *slave_scan_mac = xc_ble_scan_mac(NULL);
            sprintf(rsp, "FInd idx success =%02X%02X%02X%02X%02X%02X", slave_scan_mac[0], slave_scan_mac[1], slave_scan_mac[2], slave_scan_mac[3], slave_scan_mac[4], slave_scan_mac[5]);
        }
		return AT_RESULT_OK;
    }
    else
    {
			return AT_RESULT_WRONG;
    }
}




static const at_cmd_t g_at_cmds_table[] = {
	{"HELP", at_cmd_help, "AT+HELP: Show all command.\r\n"},
    {"SCAN", at_cmd_scan, "AT+SCAN: Scan and Query/Get the Corresponding BLE Device.\r\n"},
    {"CON", at_cmd_conn, "AT+CONN: Retrieve / connect to the corresponding device\r\n"},
	{"RST", at_cmd_rst, "AT+RST: Reset the module.\r\n"},
	{"BAUD", at_cmd_baud, "AT+BAUD: Set/Get the uart baud rate.\r\n"},
	{"NAME", at_cmd_name, "AT+NAME: Set/Get ble name.\r\n"},
	{"ADP", at_cmd_adp, "AT+ADP: Set/Get ble advertise parameters.\r\n"},
	{"ADV", at_cmd_adv, "AT+ADV: Set/Get ble advertise data.\r\n"},
	{"ADVAL", at_cmd_adval, "AT+ADVAL: Start/Stop ble advertise.\r\n"},
	//{"CIT", at_cmd_cit, "AT+CIT: Set/Get ble connection data.\r\n"},
	{"DISC", at_cmd_disc, "AT+DISC: Disconnect ble.\r\n"},
	{"POWER", at_cmd_power, "AT+POWER: Set/Get tx power.\r\n"},
	{"MAC", at_cmd_mac, "AT+MAC: Set/Get mac address.\r\n"},
	{"VER", at_cmd_ver, "AT+VER: Get the version.\r\n"},
	//{"PID", at_cmd_pid, "AT+PID: Set/Ge PID.\r\n"},
    #if (SLEEP_ENABLE)
#if CONFIG_SUPPORT_DEEPSLEEP
	{"SLEEP", at_cmd_sleep, "AT+SLEEP: Enter deep-sleep mode.\r\n"},
#endif
    #endif
	{"SAVE", at_cmd_save, "AT+SAVE: Save setting.\r\n"},
	{"RESTORE", at_cmd_restore, "AT+RESTORE: Reload the default setting and reboot.\r\n"},
	//{"OTA", at_cmd_ota, "AT+OTA: Firmware update.\r\n"},
	{NULL, NULL, NULL}
};

static at_cmd_t *at_find_cmd(char *cmd_name)
{
	at_cmd_t *p_table = (at_cmd_t *)&user_define_at_cmds_table[0];
	while (p_table->name != NULL && p_table->func != NULL)
	{
		if (strcmp(cmd_name, p_table->name) == 0)
		{
			return p_table;
		}
		p_table++;
	}

	p_table = (at_cmd_t *)&g_at_cmds_table[0];
	while (p_table->name != NULL && p_table->func != NULL)
	{
		if (strcmp(cmd_name, p_table->name) == 0)
		{
			return p_table;
		}
		p_table++;
	}

	return NULL;
}

int xc_at_process_cmd(uint8_t *data, int len, char *rsp, int rsp_buf_len)
{
	char cmd_name[ATCMD_NAME_MAX_SIZE];
	uint8_t bpara = 0; 
	char *p_data = NULL;
	int p_data_len = 0;
	at_cmd_t *p_cmd = NULL;
	int i, j = 0;

	memset(cmd_name, 0, sizeof(cmd_name));
	for (i = 3; i < len; i++)
	{
		if (data[i] == '=')
			bpara = 1;
		else if (data[i] == '\r' || data[i] == '\n')
			break;
		else
		{
			if (bpara == 0)
				cmd_name[j++] = toupper(data[i]);
			else
			{
				if (p_data == NULL)
					p_data = (char *)(data+i);
				p_data_len++;
			}
		}
	}

	if (j <= 0 || j >= ATCMD_NAME_MAX_SIZE)
	{
		xc_debug("[ATCMD] cmd_name parse failed\r\n");
		return AT_RESULT_ERROR;
	}

	p_cmd = at_find_cmd(cmd_name);
	if (p_cmd == NULL)
	{
		xc_debug("[ATCMD] not found cmd: %s (len=%d)\r\n", cmd_name, j);
		return AT_RESULT_ERROR;
	}

	//xc_debug("[ATCMD] cmd: %s, data: %s, data_len: %d\r\n", cmd_name, p_data, p_data_len);
	return p_cmd->func(p_data, p_data_len, rsp, rsp_buf_len);
}

int xc_at_data_handle(uint8_t *data, int len, at_rsp_func_t rsp_func)
{
	char rsp[256];
	int ret;

	if (rsp_func == NULL)
		return -1;
	g_at_cmd_rsp_func = rsp_func;

	memset(rsp, 0, sizeof(rsp));
	ret = xc_at_process_cmd(data, len, rsp+3, sizeof(rsp)-3);
	if (ret == AT_RESULT_OK)
		memcpy(rsp, AT_RESPONSE_OK, 3);
	else if (ret == AT_RESULT_ERROR)
		strcpy(rsp, AT_RESPONSE_ERROR);
	else if (ret == AT_RESULT_WRONG)
		strcpy(rsp, AT_RESPONSE_WRONG);
	else if (ret == AT_RESULT_DENY)
		strcpy(rsp, AT_RESPONSE_DENY);
	else if (ret == AT_RESULT_NONE)
		strcpy(rsp, "");

	if (strlen(rsp) > 0)
	{
		strcat(rsp, AT_RESPONSE_EOF);
		g_at_cmd_rsp_func((uint8_t *)rsp, strlen(rsp));
	}
	return 0;
}

