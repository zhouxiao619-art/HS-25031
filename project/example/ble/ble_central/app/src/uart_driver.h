/*!
 * \file      uart_driver.h
 *
 * \brief     串口驱动模块头文件 (GPIO14/GPIO15, UART1)
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __UART_DRIVER_H__
#define __UART_DRIVER_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xc6xxx.h"
#include "xc_drv_uart.h"
#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
                                     Macros
 -------------------------------------------------------------------------------------*/
#define UART_BUFFER_LEN   128

/*------------------------------------------------------------------------------------
                                    TypeDef
 -------------------------------------------------------------------------------------*/
/**
 * @brief 串口用户控制结构体
 */
typedef struct {
    uint8_t r_buff[256];      /*!< 接收缓冲区 */
    uint8_t w_buff[256];      /*!< 发送缓冲区 */
    uint8_t r_len;           /*!< 接收长度 */
    bool rx_done;            /*!< 接收完成标志 */
} uart_user_t;

/*------------------------------------------------------------------------------------
                                 Global Variables
 -------------------------------------------------------------------------------------*/
extern uart_user_t uart_user_ctl;

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 初始化串口驱动 (UART1, GPIO14/GPIO15, 115200)
 * @return void
 */
void uart_driver_init(void);

/**
 * @brief 发送数据
 * @param data 要发送的数据指针
 * @param len 数据长度
 */
void uart_driver_send_data(uint8_t *data, uint16_t len);

/**
 * @brief 发送字符串
 * @param str 要发送的字符串 (以'\0'结尾)
 */
void uart_driver_send_string(const char *str);

/**
 * @brief 格式化发送 (类似printf)
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 发送的字符数
 */
int uart_driver_printf(const char *format, ...);

/**
 * @brief 检查是否有数据可读
 * @return true: 有数据, false: 无数据
 */
bool uart_driver_data_available(void);

/**
 * @brief 读取接收到的数据
 * @param data 数据缓冲区
 * @param max_len 最大读取长度
 * @return 实际读取的长度
 */
uint16_t uart_driver_receive_data(uint8_t *data, uint16_t max_len);

/**
 * @brief 清空接收缓冲区
 */
void uart_driver_flush_rx(void);

/**
 * @brief 检查接收是否完成 (基于超时检测)
 * @return true: 接收完成(超时), false: 正在接收或没有数据
 * 
 * @note 此函数需要定期调用(建议在主循环中每10ms调用一次)
 *       如果超过50ms时间没有新数据，认为接收完成
 *       比固定10ms延迟更灵活可靠，适用于不同长度的数据包
 */
bool uart_driver_is_receive_complete(void);

#ifdef __cplusplus
}
#endif

#endif /* __UART_DRIVER_H__ */

