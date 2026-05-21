#include "xc_main.h"
#include "xc_head.h"

#include "uart_task.h"
#include <ctype.h>


#define UART_TASK_BUF_SIZE 256
#define UART_DATA_WAIT_TIME 50

static task_handle_t g_uart_task;
static uart_handle_t g_uart_handle = NULL;
static uint8_t g_uart_buf[UART_TASK_BUF_SIZE];

uint8_t g_uart_do_save = 0;
uint8_t g_uart_after_save = 0;
uint32_t g_uart_save_time = 0;


#define AT_CMD_HDR	("AT+")

static int uart_data_is_atcmd(uint8_t *data, int len)
{
	char cmd_hdr[4];
	int i;

	if (len <= 3)
		return 0;

	cmd_hdr[0]=(char)toupper((int)data[0]);
	cmd_hdr[1]=(char)toupper((int)data[1]);
	cmd_hdr[2]=(char)toupper((int)data[2]);
	cmd_hdr[3]='\0';

	if (memcmp(cmd_hdr, AT_CMD_HDR, strlen(AT_CMD_HDR)) != 0)
		return 0;

	for (i = 0; i < len; i++)
	{
		if (data[i] == '\r' || data[i] == '\n')
			return 1;
	}
	return 0;
}

int uart_data_send(uint8_t *data, int len)
{
	return xc_uart_send(g_uart_handle, data, len);
}

static void uart_data_handle(uint8_t *data, int len)
{
	//xc_debug("uart recv %d bytes\r\n", len);
	//xc_debug_hex(data, len);

	if (uart_data_is_atcmd(data, len))
	{
		xc_at_data_handle(data, len, uart_data_send);
	}
	else
	{
		extern uart_event_callback_t g_uart_event_callback;
		if (g_uart_event_callback)
			len = g_uart_event_callback(UART0_EVENT_DATA, data, len);
	}
}

static void uart_do_save_check(void)
{
	if (!(g_uart_do_save != 0 && xc_sys_get_time() - g_uart_save_time > 100))
		return;
	g_uart_save_time = xc_sys_get_time();

	if (g_uart_do_save == 1 && xc_flash_operation_is_finish())
	{
		xc_config_save(CONFIG_WRITE_FLAG);
		g_uart_do_save = 2;
	}
	if (g_uart_do_save == 2 && xc_flash_operation_is_finish())
	{
		if (g_uart_after_save == 1)
			uart_data_send(AT_RESPONSE_OK AT_RESPONSE_EOF, strlen(AT_RESPONSE_OK AT_RESPONSE_EOF));
		else if (g_uart_after_save == 2)
			xc_sys_reset();
		g_uart_do_save = 0;
		g_uart_after_save =0;
	}
}

static int uart_recv_timeout(int baudrate)
{
#if 0
	if (baudrate == 4800)
		return 200;
	else if (baudrate == 9600)
		return 100;
	else if (baudrate == 19200)
		return 100;
	else if (baudrate == 38400)
		return 100;
	else if (baudrate == 57600)
		return 100;
	else //>=115200
		return UART_DATA_WAIT_TIME;
#else
	return UART_DATA_WAIT_TIME;
#endif
}

static void uart_task(void)
{
	static int recv_num = 0;
	static uint32_t recv_time = 0;
	int len;

	if (g_uart_handle == NULL)
		g_uart_handle = xc_uart_open(0, g_config_file.baudrate);

	len = xc_uart_recv(g_uart_handle, g_uart_buf + recv_num, UART_TASK_BUF_SIZE - recv_num);
	if (len > 0)
	{
		recv_num += len;
		recv_time = xc_sys_get_time();
	}

	if (recv_num >= UART_TASK_BUF_SIZE || (recv_num > 0 && xc_sys_get_time() - recv_time > uart_recv_timeout(115200)))
	{
		uart_data_handle(g_uart_buf, recv_num);
		recv_num = 0;
		recv_time = 0;
	}

	uart_do_save_check();
}

void uart_task_start(void)
{
	xc_task_create(&g_uart_task, uart_task);
}

