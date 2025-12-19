#include <stdint.h>
#include "tm4c1294ncpdt.h"
#include "clock.h"
#include "uart.h"
#include "Devices/bus.h"
#include "Devices/cpu.h"

void LEDs_Init(void) {
    SYSCTL_RCGCGPIO_R |= 0x1020; 
    while((SYSCTL_PRGPIO_R & 0x1020) == 0); 
    GPIO_PORTN_DIR_R |= 0x03; GPIO_PORTN_DEN_R |= 0x03;
    GPIO_PORTF_DIR_R |= 0x11; GPIO_PORTF_DEN_R |= 0x11;
}

void Timer0_Init(uint32_t period) {
    SYSCTL_RCGCTIMER_R |= 0x01;
    while((SYSCTL_PRTIMER_R & 0x01) == 0);
    TIMER0_CTL_R = 0x00;
    TIMER0_CFG_R = 0x00;
    TIMER0_TAMR_R = 0x02;
    TIMER0_TAILR_R = period - 1;
    TIMER0_ICR_R = 0x01;
    TIMER0_CTL_R |= 0x01;
}

int main(void) {
    PLL_Init(); // 120 MHz
    UART_Init();
    LEDs_Init(); // Asegúrate de tener esta función definida como antes
    
    // Tiva 120MHz / 3.5MHz (Z80) = ~34 ticks
    Timer0_Init(34); 
    
    CPU_Init();
    UART_WriteString("\r\n--- Z80 Architecture Started (3.5 MHz) ---\r\n");

    while(1) {
        // Espera al Timer para sincronizar velocidad
        while(!(TIMER0_RIS_R & 0x01)); 
        TIMER0_ICR_R = 0x01; 
        
        CPU_Step();
    }
}