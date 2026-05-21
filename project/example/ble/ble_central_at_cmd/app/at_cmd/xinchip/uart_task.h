#ifndef _UART_TASK_H_
#define _UART_TASK_H_


void uart_task_start(void);

int uart_data_send(uint8_t *data, int len);


#ifdef __cplusplus
}
#endif

#endif/* _UART_TASK_H_ */

