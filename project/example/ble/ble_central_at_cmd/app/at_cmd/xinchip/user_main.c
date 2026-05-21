#include "xc_head.h"


const at_cmd_t user_define_at_cmds_table[] = {
	{NULL, NULL, NULL}
};

static int sys_event_callback(uint32_t event_id, void * param)
{
	switch (event_id)
	{
		case SYS_EVENT_REBOOT:
			xc_debug("system reboot\r\n");
			break;
		default:
			break;
	}
	return 0;
}

static int uart_recv_callback(uint32_t event_id, void *data, uint32_t len)
{
	if (event_id == UART0_EVENT_DATA)
	{
		xc_debug("uart recv %d bytes data\r\n", len);
		xc_ble_data_send(data, len);
	}

	return len;
}

static int ble_recv_callback(uint32_t event_id, void *data, uint32_t len)
{
	switch (event_id)
	{
		case BLE_EVENT_INIT:
			xc_debug("ble init\r\n");
			break;
		case BLE_EVENT_ADV_START:
			xc_debug("ble adv start\r\n");
			xc_uart_send(XC_UART0, "CONN=0\r\n", strlen("CONN=0\r\n"));
			break;
		case BLE_EVENT_ADV_STOP:
			xc_debug("ble adv stop\r\n");
			xc_uart_send(XC_UART0, "CONN=1\r\n", strlen("CONN=1\r\n"));
			break;
		case BLE_EVENT_CONNECTED:
			xc_debug("ble connected\r\n");
			xc_uart_send(XC_UART0, "CONN=2\r\n", strlen("CONN=2\r\n"));
			break;
		case BLE_EVENT_DISCONNECTED:
			xc_debug("ble disconnected\r\n");
			xc_uart_send(XC_UART0, "CONN=3\r\n", strlen("CONN=3\r\n"));
			break;
		case BLE_EVENT_NTF_ENABLE:
			xc_debug("ble enable\r\n");
			break;
		case BLE_EVENT_NTF_DISABLE:
			xc_debug("ble disable\r\n");
			break;
		case BLE_EVENT_NTF_DATA:
			xc_debug("ble recv %d bytes data\r\n", len);
			xc_uart_send(XC_UART0, data, len);
			break;
		default:
			break;
	}
	return 0;
}

int user_main(void)
{
	xc_debug("start user_main %s %s\r\n", __DATE__, __TIME__);

	if (xc_sys_register_event((sys_event_callback_t)sys_event_callback) != XC_SUCCESS)
	{
		xc_debug("register uart callback fail!\r\n");
	}

	if (xc_uart_register_callback((uart_event_callback_t)uart_recv_callback) != XC_SUCCESS)
	{
		xc_debug("register uart callback fail!\r\n");
	}

	if (xc_ble_register_callback((ble_event_callback_t)ble_recv_callback) != XC_SUCCESS)
	{
		xc_debug("register ble callback fail!\r\n");
	}

	return XC_SUCCESS;
}

