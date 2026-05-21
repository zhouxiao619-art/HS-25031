#include "xc_main.h"
#include "xc_head.h"
#include "ringbuf.h"
#include "xc_gap_api.h"

#define BLE_SEND_USE_LIST

static uint8_t g_ble_is_start = 0;
static uint8_t g_ble_is_connected = 0;
static uint8_t g_ble_ntf_is_enable = 0;
static ble_event_callback_t g_ble_event_callback = NULL;



#define MIN_NUM(a, b) ((a < b) ? (a) : (b))

#define BLE_SEND_RINGBUF_SIZE 512
#define BLE_SEND_BUF_SIZE 256

static struct ringbuf g_ble_send_ringbuf;
static uint8_t g_ble_send_ringbuf_buf[BLE_SEND_RINGBUF_SIZE];
static uint8_t g_ble_is_in_sending = 0;
static uint32_t g_ble_send_ringbuf_overflow = 0;

WEAK int ble_send_notify_data(uint8_t *buffer, int length)
{
	(void)buffer;
	(void)length;

	return 0;
}

void ble_data_send_callback(void)
{
	uint8_t buf[BLE_SEND_BUF_SIZE];
	int len = 0;
	int ch;
	int bytes;

	g_ble_is_in_sending = 0;
	bytes = ringbuf_elements(&g_ble_send_ringbuf);
	bytes = MIN_NUM(bytes, xc_ble_get_mtu_size() - 3);
	bytes = MIN_NUM(bytes, BLE_SEND_BUF_SIZE);
	if (bytes > 0)
	{
		while (len < bytes)
		{
			if ((ch = ringbuf_get(&g_ble_send_ringbuf)) == -1)
				break;
			buf[len++] = (uint8_t)(ch & 0xFF);
		}

		g_ble_is_in_sending = 1;
		ble_send_notify_data(buf, len);
	}
}

static int ble_data_send(uint8_t *data, int len)
{
	int send_len = 0;

	while (send_len < len)
	{
		if (ringbuf_put(&g_ble_send_ringbuf, data[send_len]) == 0)
		{
			g_ble_send_ringbuf_overflow += (len - send_len);
			xc_debug("ble send overflow %d bytes\r\n", g_ble_send_ringbuf_overflow);
			break;
		}
		send_len++;
	}

	if (g_ble_is_in_sending == 0)
	{
		ble_data_send_callback();
	}
	return send_len;
}

int xc_ble_status_callback(int status)
{
	if (status == BLE_EVENT_INIT)
	{
		g_ble_is_start = 1;
	}
	else if (status == BLE_EVENT_ADV_START)
	{
	}
	else if (status == BLE_EVENT_ADV_STOP)
	{
	}
	else if (status == BLE_EVENT_CONNECTED)
	{
		g_ble_is_connected = 1;
#ifdef BLE_SEND_USE_LIST
		ringbuf_init(&g_ble_send_ringbuf, (uint8_t *)g_ble_send_ringbuf_buf, BLE_SEND_RINGBUF_SIZE);
		g_ble_is_in_sending = 0;
#endif
	}
	else if (status == BLE_EVENT_DISCONNECTED)
	{
		g_ble_is_connected = 0;
	}
	else if (status == BLE_EVENT_NTF_ENABLE)
	{
		g_ble_ntf_is_enable = 1;
	}
	else if (status == BLE_EVENT_NTF_DISABLE)
	{
		g_ble_ntf_is_enable = 0;
	}

	if (g_ble_event_callback)
		g_ble_event_callback(status, NULL, 0);

	return 0;
}

int xc_ble_data_recv_callback(void *data, uint32_t bytes)
{
	if (g_ble_event_callback)
		g_ble_event_callback(BLE_EVENT_NTF_DATA, data, bytes);

	return 0;
}

/*int xc_ble_set_mtu_size_callback(uint16_t mtu)
{
	g_ble_mtu_size = mtu;
	return 0;
}*/

int xc_ble_is_start(void)
{
	if (g_ble_is_start)
		return 1;
	else
		return 0;
}

int xc_ble_is_connected(void)
{
	if (g_ble_is_connected)
		return 1;
	else
		return 0;
}

int xc_ble_data_send(void *data, uint32_t bytes)
{
	printf("%s g_ble_is_connected = %d  g_ble_ntf_is_enable = %d \n", __func__, g_ble_is_connected, g_ble_ntf_is_enable);
	if (!g_ble_is_connected || !g_ble_ntf_is_enable)
		return 0;

	return ble_data_send(data, bytes);
}

WEAK uint16_t get_mtu_size(void)
{
	return 23; // Default MTU size
}

int xc_ble_get_mtu_size(void)
{
	extern uint16_t get_mtu_size();
	return (int)get_mtu_size();
}

uint8_t *xc_ble_get_mac(uint8_t *mac)
{
	uint8_t *ble_mac;

	if (g_config_file.mac[0] != 0 || g_config_file.mac[1] != 0 || g_config_file.mac[2] != 0 || g_config_file.mac[3] != 0 || g_config_file.mac[4] != 0 || g_config_file.mac[5] != 0)
		ble_mac = (uint8_t *)g_config_file.mac;
	else
	{
		extern const uint8_t DEFAULT_BLE_MAC[6];
		ble_mac = (uint8_t *)DEFAULT_BLE_MAC;
	}

	if (mac)
		memcpy(mac, ble_mac, 6);
	return ble_mac;
}

uint8_t *xc_ble_slave_mac(uint8_t *mac)
{
	uint8_t *ble_slave_mac;

	if (g_config_file.slave_mac[0] != 0 || g_config_file.slave_mac[1] != 0 || g_config_file.slave_mac[2] != 0 || g_config_file.slave_mac[3] != 0 || g_config_file.slave_mac[4] != 0 || g_config_file.slave_mac[5] != 0)
	ble_slave_mac = (uint8_t *)g_config_file.slave_mac;
	else
	{
		extern const uint8_t DEFAULT_SLAVE_MAC[6];
		ble_slave_mac = (uint8_t *)DEFAULT_SLAVE_MAC;
	}

	if (mac)
		memcpy(mac, ble_slave_mac, 6);
	return ble_slave_mac;
}

uint8_t *xc_ble_scan_mac(uint8_t *mac)
{
	uint8_t *ble_scan_mac;

	if (g_config_file.scan_mac[0] != 0 || g_config_file.scan_mac[1] != 0 || g_config_file.scan_mac[2] != 0 || g_config_file.scan_mac[3] != 0 || g_config_file.scan_mac[4] != 0 || g_config_file.scan_mac[5] != 0)
		ble_scan_mac = (uint8_t *)g_config_file.scan_mac;
	else
	{
		extern const uint8_t DEFAULT_SLAVE_MAC[6];
		ble_scan_mac = (uint8_t *)DEFAULT_SLAVE_MAC;
	}
	if (mac)
		memcpy(mac, ble_scan_mac, 6);
	return ble_scan_mac;
}

int xc_disconnect(void)
{
	if (g_ble_is_connected)
	{
		xc_ble_disconnect(0x0, 0x16);
	}

	return 0;
}

int xc_ble_register_callback(ble_event_callback_t p_callback)
{
	g_ble_event_callback = p_callback;
	return 0;
}
