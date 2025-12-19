#ifndef RAM_H_
#define RAM_H_

#include <stdint.h>

#define SIM_RAM_SIZE 0x10000 // 64KB

void RAM_Write(uint16_t addr, uint8_t data);
uint8_t RAM_Read(uint16_t addr);

#endif