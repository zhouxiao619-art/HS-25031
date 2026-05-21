#ifndef _USER_UART_H
#define _USER_UART_H

// int User_Uart_Init(unsigned long baud_rate);
// int HAL_ConsoleWrite(int Length, unsigned char *Buffer);
// int HAL_ConsoleRead(int Length, unsigned char *Buffer);
// void HAL_UART_Int_Init(unsigned long baud_rate);
// unsigned short HAL_UART_Int_Send(unsigned char *Data, unsigned short Length);
// unsigned short HAL_UART_Int_Recv(unsigned char *Data, unsigned short Length);
// unsigned short HAL_UART_Int_GetRxCount(void);
// unsigned short HAL_UART_Int_GetRxFree(void);
// void HAL_UART_Int_ClearRxFifo(void);

unsigned int hal_console_init(unsigned long baud_rate);
unsigned int hal_console_write(unsigned char *buffer, unsigned int length);
unsigned int hal_console_read(unsigned int length, unsigned char *buffer);
unsigned int hal_console_get_rx_space(void);
unsigned int hal_console_get_rx_data_length(void);
void hal_console_clear_rx_fifo(void);

#define UART_BAUD_SET 115200
#endif
