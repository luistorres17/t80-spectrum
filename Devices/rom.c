#include "rom.h"

// Programa Z80 Compactado: Control de LEDs por UART
// 'A' (0x41): Enciende 4 LEDs
// 'B' (0x42): Apaga 4 LEDs
// 'a' (0x61): Enciende 2 LEDs
// 'b' (0x62): Apaga 2 LEDs

const uint8_t guest_rom[1024] = {
    // --- BUCLE PRINCIPAL (Direcciones 0x0000 - 0x0019) ---
    0x3A, 0x00, 0xFF, // 00: LD A, (FF00)  ; Leer UART
    
    0xFE, 0x41,       // 03: CP 'A'
    0xCA, 0x1A, 0x00, // 05: JP Z, 001Ah   ; Salta a Rutina A
    
    0xFE, 0x42,       // 08: CP 'B'
    0xCA, 0x25, 0x00, // 0A: JP Z, 0025h   ; Salta a Rutina B
    
    0xFE, 0x61,       // 0D: CP 'a'
    0xCA, 0x30, 0x00, // 0F: JP Z, 0030h   ; Salta a Rutina a
    
    0xFE, 0x62,       // 12: CP 'b'
    0xCA, 0x3D, 0x00, // 14: JP Z, 003Dh   ; Salta a Rutina b
    
    0xC3, 0x00, 0x00, // 17: JP 0000h      ; Repetir bucle
    
    // --- RUTINA A: 4 LEDs ON (Inicio: 0x001A) ---
    0x3E, 0x03,       // 1A: LD A, 03h     ; Patrón binario '11'
    0x32, 0x02, 0xFF, // 1C: LD (FF02), A  ; Puerto N ON
    0x32, 0x03, 0xFF, // 1F: LD (FF03), A  ; Puerto F ON
    0xC3, 0x00, 0x00, // 22: JP 0000h      ; Volver

    // --- RUTINA B: 4 LEDs OFF (Inicio: 0x0025) ---
    0x3E, 0x00,       // 25: LD A, 00h     ; Patrón '00'
    0x32, 0x02, 0xFF, // 27: LD (FF02), A  ; Puerto N OFF
    0x32, 0x03, 0xFF, // 2A: LD (FF03), A  ; Puerto F OFF
    0xC3, 0x00, 0x00, // 2D: JP 0000h      ; Volver

    // --- RUTINA a: 2 LEDs ON (Inicio: 0x0030) ---
    0x3E, 0x03,       // 30: LD A, 03h
    0x32, 0x02, 0xFF, // 32: LD (FF02), A  ; Puerto N ON
    0x3E, 0x00,       // 35: LD A, 00h
    0x32, 0x03, 0xFF, // 37: LD (FF03), A  ; Puerto F OFF
    0xC3, 0x00, 0x00, // 3A: JP 0000h

    // --- RUTINA b: 2 LEDs OFF (Inicio: 0x003D) ---
    0x3E, 0x00,       // 3D: LD A, 00h
    0x32, 0x02, 0xFF, // 3F: LD (FF02), A  ; Puerto N OFF
    0xC3, 0x00, 0x00  // 42: JP 0000h
};

uint8_t ROM_Read(uint32_t addr) {
    if (addr < sizeof(guest_rom)) {
        return guest_rom[addr];
    }
    return 0x00; // NOP en Z80
}