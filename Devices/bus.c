#include "bus.h"
#include "ram.h"
#include "rom.h"
#include "../uart.h"
#include "../tm4c1294ncpdt.h"

uint8_t Bus_Read(uint16_t addr) {
    if (addr == 0xFF00) return (uint8_t)UART_ReadChar();
    if (addr < 0x8000) return ROM_Read(addr);
    return RAM_Read(addr - 0x8000);
}

void Bus_Write(uint16_t addr, uint8_t data) {
    if (addr == 0xFF01) { UART_WriteChar((char)data); return; }
    if (addr == 0xFF02) { GPIO_PORTN_DATA_R = data; return; }
    if (addr == 0xFF03) {
        uint32_t val = 0;
        if (data & 0x01) val |= 0x10; // PF4
        if (data & 0x02) val |= 0x01; // PF0
        GPIO_PORTF_DATA_R = val; return;
    }
    if (addr >= 0x8000) RAM_Write(addr - 0x8000, data);
}