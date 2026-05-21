#include "xc_main.h"
#include "xc_head.h"
#include "ringbuf.h"

#include "xc6xxx.h"

#define UART0_IRQ_SIZE 256

static uint8_t g_uart_init[2] = {0, 0};
static struct ringbuf g_uart0_ringbuf;
static uint8_t g_uart0_ringbuf_buf[UART0_IRQ_SIZE];
uart_event_callback_t g_uart_event_callback = NULL;
static uint32_t g_uart0_ringbuf_buf_overflow = 0;

static FUNC_IN_RAM void UART0_handler_callback(uint8_t *buff, uint16_t len)
{
	if (g_uart_init[0] == 0)
		return;

	int i;
	for (i = 0; i < len; i++)
	{
		if (ringbuf_put(&g_uart0_ringbuf, buff[i]) == 0)
		{
			g_uart0_ringbuf_buf_overflow += (len - i);
			xc_debug("uart0 irq overflow %d bytes\r\n", g_uart0_ringbuf_buf_overflow);
			break;
		}
	}
}

static FUNC_IN_RAM void UART_handler_callback(uint8_t *buff, uint16_t len)
{
		UART0_handler_callback(buff, len);
}

static uint32_t conv_baudrate(int baudrate)
{
	if (baudrate == 4800)
		return UART_BAUDRATE_4800;
	else if (baudrate == 9600)
		return UART_BAUDRATE_9600;
	else if (baudrate == 19200)
		return UART_BAUDRATE_19200;
	else if (baudrate == 38400)
		return UART_BAUDRATE_38400;
	else if (baudrate == 57600)
		return UART_BAUDRATE_57600;
	else if (baudrate == 115200)
		return UART_BAUDRATE_115200;
	else if (baudrate == 230400)
		return UART_BAUDRATE_230400;
	else if (baudrate == 921600)
		return UART_BAUDRATE_921600;
	else if (baudrate == 1000000)
		return UART_BAUDRATE_1M;
	else
		return UART_BAUDRATE_115200;
}

uart_handle_t xc_uart_open(int uart_id, int baudrate)
{
	if (uart_id != 0 && uart_id != 1)
		return NULL;

	if (g_uart_init[uart_id] != 0)
		return NULL;

	if (uart_id == 0)
	{
		printf("%s\n", __func__);
		ringbuf_init(&g_uart0_ringbuf, (uint8_t *)g_uart0_ringbuf_buf, UART0_IRQ_SIZE);

		// because modeify retarget UART, need config UART pin
		GPIO_InitCfg_t gpio_cfg = {0};
		gpio_cfg.Mux = GPIO_Mux0;
		gpio_cfg.Pull = GPIO_PULLUP;
		gpio_cfg.Int = NOT_INT;

		gpio_cfg.Pin = GPIO_18;
		gpio_cfg.Dir = GPIO_DIR_OUTPUT;
		gpio_cfg.FunSel = UART1_TX;
		xc_gpio_init(&gpio_cfg);

		gpio_cfg.Pin = GPIO_19;
		gpio_cfg.Dir = GPIO_DIR_INPUT;
		gpio_cfg.FunSel = UART1_RX;
		xc_gpio_init(&gpio_cfg);

		UART_InitCfg_t uart_cfg = {0};
		uart_cfg.Parity = UART_PARITY_DISABLE;
		uart_cfg.StopBits = UART_TCR_STOP_1BITS;
		uart_cfg.WordLength = UART_DATA_8_BITS;
		uart_cfg.BaudRate = conv_baudrate(baudrate);
		uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

		xc_uart_init(UART1_IDX, &uart_cfg);
		xc_uart_register_receive_cb(UART1_IDX, UART_handler_callback);
		xc_uart_enable_rx_it(UART1_IDX);
		NVIC_EnableIRQ(UART1_IRQn);

		g_uart_init[0] = 1;
		return (uart_handle_t)XC_UART0;
	}
	else if (uart_id == 1)
	{
	}

	return NULL;
}

int xc_uart_recv(uart_handle_t uart_handle, void *data, uint32_t bytes)
{
	int len = 0;
	int ch;
	int uart_id = (int)uart_handle - (int)XC_UART0;
	uint8_t *p_data = (uint8_t *)data;

	if (g_uart_init[uart_id] == 0)
		return -1;

	if (uart_id == 0)
	{
		while (len < bytes)
		{
			if ((ch = ringbuf_get(&g_uart0_ringbuf)) == -1)
				break;

			p_data[len++] = (uint8_t)(ch & 0xFF);
		}
	}
	else if (uart_id == 1)
	{
	}

	return len;
}

int xc_uart_send(uart_handle_t uart_handle, void *data, uint32_t bytes)
{
	int uart_id = (int)uart_handle - (int)XC_UART0;

	if (g_uart_init[uart_id] == 0)
		return -1;

	if (uart_id == 0)
	{
		xc_uart_send_data(UART1_IDX, data, bytes);
	}
	else if (uart_id == 1)
	{
	}

	return bytes;
}

int xc_uart_close(uart_handle_t uart_handle)
{
	int uart_id = (int)uart_handle - (int)XC_UART0;

	if (g_uart_init[uart_id] == 0)
		return -1;

	if (uart_id == 0)
	{
	}
	else if (uart_id == 1)
	{
	}

	g_uart_init[uart_id] = 0;
	return XC_SUCCESS;
}

int xc_uart_register_callback(uart_event_callback_t p_callback)
{
	g_uart_event_callback = p_callback;
	return XC_SUCCESS;
}
