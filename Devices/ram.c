#include "ram.h"

// Reservamos un bloque alineado en la SRAM de la Tiva C
static uint8_t guest_ram[SIM_RAM_SIZE];

void RAM_Write(uint16_t addr, uint8_t data) {
    guest_ram[addr] = data;
}

uint8_t RAM_Read(uint16_t addr) {
    return guest_ram[addr];
}