#ifndef _XC_UART_H_
#define _XC_UART_H_

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Uart handle.
   */
  typedef void *uart_handle_t;

/**
 * @brief Uart handle definition.
 */
#define XC_UART0 (uart_handle_t)(1)
#define XC_UART1 (uart_handle_t)(2)

  /**
   * @brief Uart event types.
   */
  enum UART_EVENT_E
  {
    UART0_EVENT_DATA = 0
  };

  /**
   * @brief Uart event handler definition.
   *
   * @param event - uart event id.
   * @param data - uart event data.
   * @param len - the length of uart event data.
   *
   * @return None.
   */
  typedef int (*uart_event_callback_t)(uint32_t event, void *data, uint32_t len);

  /**uart_task
   * @brief Open uart.
   *
   * @param uart_id - uart id (0~1).
   * @param baudrate - uart baudrate.
   *
   * @return the handle of uart, NULL is failure.
   */
  uart_handle_t xc_uart_open(int uart_id, int baudrate);

  /**
   * @brief Recv data from uart.
   *
   * @param uart_handle - the handle of uart.
   * @param data - buffer to store received data.
   * @param bytes - the length of the data you want to receive.
   *
   * @return the length of data received.
   */
  int xc_uart_recv(uart_handle_t uart_handle, void *data, uint32_t bytes);

  /**
   * @brief Send data through uart.
   *
   * @param uart_handle - the handle of uart.
   * @param data - data to be sent.
   * @param bytes - the length of data.
   *
   * @return the length of data sent.
   */
  int xc_uart_send(uart_handle_t uart_handle, void *data, uint32_t bytes);

  /**
   * @brief Close uart.
   *
   * @param uart_handle - the handle of uart.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_uart_close(uart_handle_t uart_handle);

  /**
   * @brief Register uart callback.
   *
   * @param p_callback - callback function.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_uart_register_callback(uart_event_callback_t p_callback);

#ifdef __cplusplus
}
#endif

#endif /* _XC_UART_H_ */
