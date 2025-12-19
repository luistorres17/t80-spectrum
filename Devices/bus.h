#ifndef DEVICES_BUS_H_
#define DEVICES_BUS_H_

#include <stdint.h>

// Funciones maestras que el CPU usará
uint8_t Bus_Read(uint16_t addr);
void Bus_Write(uint16_t addr, uint8_t data);

#endif