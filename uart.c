#include "tm4c1294ncpdt.h"
#include "uart.h"

void UART_Init(void) {
    // 1. Activar relojes
    SYSCTL_RCGCUART_R |= 0x01; // UART0
    SYSCTL_RCGCGPIO_R |= 0x01; // Puerto A

    // --- CRÍTICO: Delay de estabilidad (3 ciclos) ---
    volatile uint32_t delay;
    delay = SYSCTL_RCGCGPIO_R; 

    // 2. Configuración de Pines (Bus AHB por defecto en TM4C1294)
    GPIO_PORTA_AFSEL_R |= 0x03;               
    GPIO_PORTA_PCTL_R  = (GPIO_PORTA_PCTL_R & 0xFFFFFF00) | 0x00000011; 
    GPIO_PORTA_DEN_R   |= 0x03;               

    // 3. Baud Rate para 115200 @ 120 MHz
    UART0_CTL_R  &= ~0x01;                    // Deshabilitar UART0
    UART0_IBRD_R  = 65;                       // 120,000,000 / (16 * 115200) = 65.104
    UART0_FBRD_R  = 7;                        // 0.104 * 64 + 0.5 = 7
    
    // 4. Configuración de línea (8-N-1 + FIFOs)
    UART0_LCRH_R  = 0x00000070;               
    
    // 5. Fuente de reloj: System Clock (Muy importante para que use los 120MHz)
    UART0_CC_R    = 0x00;                     
    
    // 6. Habilitar UART
    UART0_CTL_R  |= 0x0301;                   
}

void UART_WriteChar(char c) {
    while((UART0_FR_R & 0x20) != 0); // Esperar si TX FIFO está llena
    UART0_DR_R = c;
}

void UART_WriteString(char* str) {
    while(*str) UART_WriteChar(*str++);
}

char UART_ReadChar(void) {
    // Esperar mientras la FIFO de recepción esté vacía (RXFE es Bit 4)
    while((UART0_FR_R & 0x10) != 0); 
    // Retornar los 8 bits inferiores del registro de datos
    return (char)(UART0_DR_R & 0xFF);
}