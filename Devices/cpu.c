#include <stdio.h>
#include "cpu.h"
#include "bus.h"
#include "../uart.h"

Z80_Registers cpu;

void CPU_Init(void) {
    cpu.PC = 0x0000;
    cpu.SP = 0xFFFF; // Stack al final de la RAM (Top of memory)
    cpu.A = 0; cpu.F = 0;
    cpu.B = 0; cpu.C = 0;
    cpu.D = 0; cpu.E = 0;
    cpu.H = 0; cpu.L = 0;
    UART_WriteString("Z80 Core: Initialized.\r\n");
}

// Helper para actualizar bandera Zero (Z)
void update_z(uint8_t val) {
    if (val == 0) cpu.F |= FLAG_Z; else cpu.F &= ~FLAG_Z;
}

void CPU_Step(void) {
    uint8_t opcode = Bus_Read(cpu.PC++); // Fetch y avanza PC

    switch(opcode) {
        case 0x00: // NOP
            break; 

        // --- Cargas de 8 bits ---
        case 0x3E: // LD A, n
            cpu.A = Bus_Read(cpu.PC++);
            break;

        case 0x32: { // LD (nn), A
            uint16_t low = Bus_Read(cpu.PC++);
            uint16_t high = Bus_Read(cpu.PC++);
            Bus_Write((high << 8) | low, cpu.A);
            break;
        }

        case 0x3A: { // LD A, (nn)
            uint16_t low = Bus_Read(cpu.PC++);
            uint16_t high = Bus_Read(cpu.PC++);
            cpu.A = Bus_Read((high << 8) | low);
            break;
        }
        
        case 0x7C: // LD A, H
            cpu.A = cpu.H;
            break;

        // --- Cargas de 16 bits ---
        case 0x21: // LD HL, nn
            cpu.L = Bus_Read(cpu.PC++);
            cpu.H = Bus_Read(cpu.PC++);
            break;

        // --- Aritmética 8 bits ---
        case 0x3C: // INC A
            cpu.A++;
            update_z(cpu.A);
            break;
            
        case 0xB5: // OR L
            cpu.A |= cpu.L;
            update_z(cpu.A);
            // Flags S, P, N se deben ajustar según manual, simplificado aquí para Z
            cpu.F &= ~FLAG_N; 
            cpu.F &= ~FLAG_C;
            break;

        // --- Aritmética 16 bits ---
        case 0x2B: { // DEC HL
            // Decrementamos el par HL como 16 bits
            uint16_t hl = (cpu.H << 8) | cpu.L;
            hl--;
            cpu.H = (hl >> 8) & 0xFF;
            cpu.L = hl & 0xFF;
            // DEC HL no afecta banderas en Z80
            break;
        }

        // --- Saltos ---
        case 0xC3: { // JP nn
            uint16_t low = Bus_Read(cpu.PC++);
            uint16_t high = Bus_Read(cpu.PC++);
            cpu.PC = (high << 8) | low;
            break;
        }

        case 0x20: { // JR NZ, e (Salto Relativo)
            int8_t offset = (int8_t)Bus_Read(cpu.PC++);
            if (!(cpu.F & FLAG_Z)) {
                cpu.PC += offset; // Suma con signo
            }
            break;
        }
				
				case 0xFE: { // CP n (Compare Immediate)
						uint8_t val = Bus_Read(cpu.PC++);
						uint8_t res = cpu.A - val;
						
						// Actualizar Bandera Z (Zero)
						if (res == 0) cpu.F |= FLAG_Z; else cpu.F &= ~FLAG_Z;
						
						// Actualizar Bandera C (Carry) - Si A < val, hay préstamo
						if (cpu.A < val) cpu.F |= FLAG_C; else cpu.F &= ~FLAG_C;
						
						// Actualizar Bandera N (Add/Sub) - CP es una resta
						cpu.F |= FLAG_N;
						break;
				}
				
				case 0xCA: { // JP Z, nn (Jump if Zero)
						uint16_t low = Bus_Read(cpu.PC++);
						uint16_t high = Bus_Read(cpu.PC++);
						if (cpu.F & FLAG_Z) {
								cpu.PC = (high << 8) | low;
						}
						break;
				}

        default: {
            char err[64];
            sprintf(err, "Z80 HALT: Opcode Desconocido [0x%02X] en 0x%04X\r\n", opcode, cpu.PC-1);
            UART_WriteString(err);
            while(1);
        }
    }
}