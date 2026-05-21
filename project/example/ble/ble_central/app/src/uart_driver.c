/*!
 * \file      uart_driver.c
 *
 * \brief     串口驱动模块实现文件 (GPIO14/GPIO15, UART1)
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "uart_driver.h"
#include "xc_drv_gpio.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/*------------------------------------------------------------------------------------
                                 Global Variables
 -------------------------------------------------------------------------------------*/
uart_user_t uart_user_ctl;
extern volatile uint16_t tick;  /* scheduler.c：TIMER1 每 10ms +1 */
/* 超时检测相关变量 */
static uint32_t uart_last_rx_tick = 0;      /* 最后一次接收数据的时间戳 */
static bool uart_rx_timeout_flag = false;   /* 接收超时标志 */
#define UART_RX_TIMEOUT_MS 50               /* 接收超时时间(ms)，超过此时间无新数据认为接收完成 */

/*------------------------------------------------------------------------------------
                                 Private Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 串口接收回调函数 (由底层驱动调用)
 * @param buff 接收到的数据指针
 * @param len 数据长度 (底层驱动每次只传入1个字节)
 * 
 */
static void uart_receive_cb(uint8_t *buff, uint16_t len)
{  
    uint8_t data = buff[0];  /* 只处理第一个字节，因为len总是1 */
    
    /* 存入r_buff (接收缓冲区，最多256字节) */
    if (uart_user_ctl.r_len < sizeof(uart_user_ctl.r_buff)) {
        uart_user_ctl.r_buff[uart_user_ctl.r_len++] = data;
    }
    /* 如果缓冲区满，丢弃新数据（避免溢出） */
    
    /* 更新最后一次接收时间戳 */
    uart_last_rx_tick = tick;
    uart_rx_timeout_flag = false;
}

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 初始化串口驱动 (UART1, GPIO14/GPIO15, 115200)
 * @return void
 */
void uart_driver_init(void)
{
    uint8_t uart_handle = UART1_IDX;
    
    /* 配置GPIO */
    GPIO_InitCfg_t gpio_cfg = {0};
    
    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;
    
    /* GPIO14: UART1_TX */
    gpio_cfg.Pin            = GPIO_15;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel         = UART1_TX;
    xc_gpio_init(&gpio_cfg);
    
    /* GPIO15: UART1_RX */
    gpio_cfg.Pin            = GPIO_14;
    gpio_cfg.Dir            = GPIO_DIR_INPUT;
    gpio_cfg.FunSel         = UART1_RX;
    xc_gpio_init(&gpio_cfg);
    
    /* 配置UART */
    UART_InitCfg_t uart_cfg = {0};
    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_TCR_STOP_1BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_115200;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;
    
    xc_uart_init(uart_handle, &uart_cfg);
    
    /* 注册接收回调 */
    xc_uart_register_receive_cb(uart_handle, uart_receive_cb);
    
    /* 使能接收中断 */
    xc_uart_enable_rx_it(uart_handle);
    
    /* 使能NVIC中断 */
    NVIC_EnableIRQ(UART1_IRQn);
    
    /* 初始化用户控制结构体 */
    memset(&uart_user_ctl, 0, sizeof(uart_user_t));
    
    /* 初始化超时检测变量 */
    uart_last_rx_tick = 0;
    uart_rx_timeout_flag = false;
}

/**
 * @brief 发送数据
 * @param data 要发送的数据指针
 * @param len 数据长度
 */
void uart_driver_send_data(uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0) {
        return;
    }
    
    xc_uart_send_data(UART1_IDX, data, len);
}

/**
 * @brief 发送字符串
 * @param str 要发送的字符串 (以'\0'结尾)
 */
void uart_driver_send_string(const char *str)
{
    if (str == NULL) {
        return;
    }
    
    uart_driver_send_data((uint8_t *)str, strlen(str));
}

/**
 * @brief 格式化发送 (类似printf)
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 发送的字符数
 */
int uart_driver_printf(const char *format, ...)
{
    char buffer[256];
    va_list args;
    int len;
    
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    if (len > 0 && len < sizeof(buffer)) {
        uart_driver_send_data((uint8_t *)buffer, len);
    }
    
    return len;
}

/**
 * @brief 检查是否有数据可读
 * @return true: 有数据, false: 无数据
 */
bool uart_driver_data_available(void)
{
    return (uart_user_ctl.r_len > 0);
}

/**
 * @brief 读取接收到的数据
 * @param data 数据缓冲区
 * @param max_len 最大读取长度
 * @return 实际读取的长度
 */
uint16_t uart_driver_receive_data(uint8_t *data, uint16_t max_len)
{
    if (data == NULL || max_len == 0) {
        return 0;
    }
    
    uint16_t len = uart_user_ctl.r_len;
    if (len > max_len) {
        len = max_len;
    }
    
    if (len > 0) {
        memcpy(data, uart_user_ctl.r_buff, len);
    }
    
    return len;
}

/**
 * @brief 清空接收缓冲区
 */
void uart_driver_flush_rx(void)
{
    /* 清空接收缓冲区 */
    memset(&uart_user_ctl, 0, sizeof(uart_user_t));
    uart_last_rx_tick = 0;
    uart_rx_timeout_flag = false;
}

/**
 * @brief 检查接收是否完成 (基于超时检测)
 * @return true: 接收完成(超时), false: 正在接收或没有数据

 */
bool uart_driver_is_receive_complete(void)
{   
    /* 如果已经处理过超时，不再重复返回true（避免重复处理） */
    if (uart_rx_timeout_flag) {
        return false;
    }
    
    /* 如果没有数据，直接返回false */
    if (uart_user_ctl.r_len == 0) {
        uart_rx_timeout_flag = false;
        return false;
    }
    
    /* 如果从未接收过数据，返回false */
    if (uart_last_rx_tick == 0) {
        return false;
    }
    
    /* 计算时间差 (tick单位是10ms) */
    uint32_t time_diff;
    if (tick >= uart_last_rx_tick) {
        time_diff = (tick - uart_last_rx_tick) * 10;  /* 转换为ms */
    } else {
        /* 处理tick溢出情况 */
        time_diff = ((60000 - uart_last_rx_tick) + tick) * 10;
    }
    
    /* 如果超时，认为接收完成 */
    if (time_diff >= UART_RX_TIMEOUT_MS) {
        uart_rx_timeout_flag = true;
        uart_user_ctl.rx_done = true;			
        return true;
    }
    
    return false;
}

