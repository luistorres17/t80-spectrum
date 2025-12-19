#ifndef UART_H_
#define UART_H_

#include <stdint.h>

void UART_Init(void);
void UART_WriteChar(char c);
void UART_WriteString(char* str); // <--- El Linker busca este nombre exacto
char UART_ReadChar(void);

#endif