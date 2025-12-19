#ifndef DEVICES_CPU_H_
#define DEVICES_CPU_H_

#include <stdint.h>

// Banderas Z80 (Registro F) -
#define FLAG_S 0x80 // Sign
#define FLAG_Z 0x40 // Zero
#define FLAG_H 0x10 // Half Carry
#define FLAG_P 0x04 // Parity/Overflow
#define FLAG_N 0x02 // Add/Subtract
#define FLAG_C 0x01 // Carry

typedef struct {
    // Registros de 8 bits que pueden funcionar como pares de 16 bits
    uint8_t A, F; // Acumulador y Banderas
    uint8_t B, C;
    uint8_t D, E;
    uint8_t H, L;
    
    uint16_t IX, IY; // Registros de índice
    uint16_t SP;     // Stack Pointer
    uint16_t PC;     // Program Counter
    
    // Interrupts (Simplificado para esta etapa)
    uint8_t I, R;
} Z80_Registers;

extern Z80_Registers cpu; 

void CPU_Init(void);
void CPU_Step(void);

#endif