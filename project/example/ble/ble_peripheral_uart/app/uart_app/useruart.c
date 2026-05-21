#include "useruart.h"
#include "xc_drv_uart.h"
#include "xc_ring_buffer.h"

#if 1
#define UART_RX_DATA_SIZE 1024
#define UART_RX_IO GPIO_21
static uint8_t uart_rx_data[UART_RX_DATA_SIZE] = {0x00};
static xc_ring_buffer_t uart_rx_ring_buffer;
uint8_t uart_handle = UART1_IDX;
static unsigned int count_1 = 0;
static unsigned int count_2 = 0;

void count_1_add(unsigned char add_len)
{
    count_1 += add_len;
}
void count_2_add(unsigned char add_len)
{
    count_2 += add_len;
}

__RAM_CODE void uart1_Handler(uint8_t *buff, uint16_t len)
{
    if (xc_ring_buffer_bytes_free(&uart_rx_ring_buffer))
    {
        xc_ring_buffer_write(&uart_rx_ring_buffer, buff, 1);
        count_1_add(1);
    }
    else
    {
    }
    count_2_add(1);
}
#endif

unsigned int hal_console_init(unsigned long baud_rate)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    unsigned long xc_baud_rate = UART_BAUDRATE_115200; /*default baud rate 115200*/

    switch (baud_rate)
    {
    case 2400:
        xc_baud_rate = UART_BAUDRATE_2400;
        break;
    case 4800:
        xc_baud_rate = UART_BAUDRATE_4800;
        break;
    case 9600:
        xc_baud_rate = UART_BAUDRATE_9600;
        break;
    case 12800:
        xc_baud_rate = UART_BAUDRATE_12800;
        break;
    case 14400:
        xc_baud_rate = UART_BAUDRATE_14400;
        break;
    case 19200:
        xc_baud_rate = UART_BAUDRATE_19200;
        break;
    case 23040:
        xc_baud_rate = UART_BAUDRATE_23040;
        break;
    case 38400:
        xc_baud_rate = UART_BAUDRATE_38400;
        break;
    case 57600:
        xc_baud_rate = UART_BAUDRATE_57600;
        break;
    case 115200:
        xc_baud_rate = UART_BAUDRATE_115200;
        break;
    case 128000:
        xc_baud_rate = UART_BAUDRATE_128000;
        break;
    case 230400:
        xc_baud_rate = UART_BAUDRATE_230400;
        break;
    case 256000:
        xc_baud_rate = UART_BAUDRATE_256000;
        break;
    case 460800:
        xc_baud_rate = UART_BAUDRATE_460800;
        break;
    case 921600:
        xc_baud_rate = UART_BAUDRATE_921600;
        break;
    case 1000000:
        xc_baud_rate = UART_BAUDRATE_1M;
        break;
    default:
        break;
    }

    gpio_cfg.Mux = GPIO_Mux0;
    gpio_cfg.Pull = GPIO_PULLUP;
    gpio_cfg.Int = NOT_INT;

    gpio_cfg.Pin = GPIO_20;
    gpio_cfg.Dir = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel = UART1_TX;
    xc_gpio_init(&gpio_cfg);

    gpio_cfg.Pin = UART_RX_IO;
    gpio_cfg.Dir = GPIO_DIR_INPUT;
    gpio_cfg.FunSel = UART1_RX;
    xc_gpio_init(&gpio_cfg);

    UART_InitCfg_t uart_cfg = {0};

    uart_cfg.Parity = UART_PARITY_DISABLE;
    uart_cfg.StopBits = UART_TCR_STOP_1BITS;
    uart_cfg.WordLength = UART_DATA_8_BITS;
    uart_cfg.BaudRate = xc_baud_rate;
    uart_cfg.HardwareFlowControl = UART_HWFC_ENABLE;

    xc_uart_init(uart_handle, &uart_cfg);

    xc_uart_enable_rx_it(uart_handle);

    if (uart_handle == UART0_IDX)
    {
        NVIC_EnableIRQ(UART0_IRQn);
    }
    else if (uart_handle == UART1_IDX)
    {
        NVIC_EnableIRQ(UART1_IRQn);
    }
    else if (uart_handle == UART2_IDX)
    {
        NVIC_EnableIRQ(UART2_IRQn);
    }

    xc_ring_buffer_init(&uart_rx_ring_buffer, uart_rx_data, UART_RX_DATA_SIZE);
    xc_uart_register_receive_cb(UART1_IDX, uart1_Handler);

    return (0);
}
unsigned int hal_console_get_rx_space(void)
{
    return xc_ring_buffer_bytes_free(&uart_rx_ring_buffer);
}

unsigned int hal_console_get_rx_data_length(void)
{
    return xc_ring_buffer_bytes_available(&uart_rx_ring_buffer);
}

void hal_console_clear_rx_fifo(void)
{
    xc_ring_buffer_reset(&uart_rx_ring_buffer);
}

unsigned int hal_console_write(unsigned char *buffer, unsigned int length)
{
    unsigned int ret_val;

    if ((length) && (buffer))
    {
        xc_uart_send_data(uart_handle, buffer, length);
        ret_val = length;
    }
    else
        ret_val = 0;

    return (ret_val);
}

unsigned int hal_console_read(unsigned int length, unsigned char *buffer)
{
    unsigned int ret_val;

    unsigned int read_number = 0;

    unsigned int need_read_number = 0;

    if ((length) && (buffer))
    {
        need_read_number = xc_ring_buffer_bytes_available(&uart_rx_ring_buffer);

        if (need_read_number)
        {
            need_read_number = need_read_number < length ? need_read_number : length;

            xc_ring_buffer_read(&uart_rx_ring_buffer, buffer, need_read_number, &read_number);

            ret_val = read_number;
        }
        else
        {
            ret_val = 0;
        }
    }
    else
        ret_val = 0;

    return (ret_val);
}
