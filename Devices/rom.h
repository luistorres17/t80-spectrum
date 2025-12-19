#ifndef ROM_H_
#define ROM_H_

#include <stdint.h>

#define SIM_ROM_SIZE 0x8000 // 32KB de ejemplo (puedes subir a 512KB)

uint8_t ROM_Read(uint32_t addr);

#endif