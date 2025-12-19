#include "rom.h"

// Programa Z80: Efecto KITT Rápido
// Velocidad ajustada para fluidez a 3.5 MHz

const uint8_t guest_rom[1024] = {
    // --- SETUP ---
    0x3E, 0x01,       // 0000: LD A, 01h      
    
    // --- SCAN LEFT ---
    0xCD, 0x20, 0x00, // 0002: CALL 0020h     
    0xCB, 0x07,       // 0005: RLC A          
    0xFE, 0x02,       // 0007: CP 02h         
    0x20, 0xF9,       // 0009: JR NZ, -7      
    
    // --- SCAN RIGHT ---
    0xCD, 0x20, 0x00, // 000B: CALL 0020h     
    0xCB, 0x0F,       // 000E: RRC A          
    0xFE, 0x01,       // 0010: CP 01h         
    0x20, 0xF9,       // 0012: JR NZ, -7      
    
    0xC3, 0x02, 0x00, // 0014: JP 0002h       

    // --- RELLENO ---
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

    // --- SUBRUTINA: DELAY AJUSTADO (0x0020) ---
    0x32, 0x02, 0xFF, // 0020: LD (FF02), A   
    0x32, 0x03, 0xFF, // 0023: LD (FF03), A   
    
    0xF5,             // 0026: PUSH AF        
    
    // CAMBIO 1: Bucle externo a 1 sola vuelta (antes 05h)
    0x06, 0x01,       // 0027: LD B, 01h      
    
    // CAMBIO 2: Bucle interno a 0x4000 (antes FFFFh)
    // Little Endian: 00h (Low), 40h (High)
    0x21, 0x00, 0x40, // 0029: LD HL, 4000h   
    
    // Bucle de espera
    0x2B,             // 002C: DEC HL
    0x7C,             // 002D: LD A, H
    0xB5,             // 002E: OR L
    0x20, 0xFB,       // 002F: JR NZ, -5      
    
    0x10, 0xF6,       // 0031: DJNZ, -10      
    
    0xF1,             // 0033: POP AF         
    0xC9              // 0034: RET
};

uint8_t ROM_Read(uint32_t addr) {
    if (addr < sizeof(guest_rom)) return guest_rom[addr];
    return 0x00;
}