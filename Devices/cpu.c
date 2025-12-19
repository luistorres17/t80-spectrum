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

// Empujar 16 bits al Stack
void Stack_Push(uint16_t val) {
    cpu.SP--;
    Bus_Write(cpu.SP, (val >> 8) & 0xFF); // High byte
    cpu.SP--;
    Bus_Write(cpu.SP, val & 0xFF);        // Low byte
}

// Sacar 16 bits del Stack
uint16_t Stack_Pop(void) {
    uint16_t low = Bus_Read(cpu.SP);
    cpu.SP++;
    uint16_t high = Bus_Read(cpu.SP);
    cpu.SP++;
    return (high << 8) | low;
}

void update_flags_logic(uint8_t res) {
    cpu.F = 0;
    if (res == 0) cpu.F |= FLAG_Z;
    if (res & 0x80) cpu.F |= FLAG_S;
    
    // Paridad (P/V): Cuenta bits a 1. Si es par, P=1.
    int ones = 0;
    for(int i=0; i<8; i++) if((res >> i) & 1) ones++;
    if ((ones % 2) == 0) cpu.F |= FLAG_P;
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
				// --- STACK & SUBRUTINAS ---
        
        case 0xC5: // PUSH BC
            Stack_Push((cpu.B << 8) | cpu.C);
            break;
        case 0xD5: // PUSH DE
            Stack_Push((cpu.D << 8) | cpu.E);
            break;
        case 0xE5: // PUSH HL
            Stack_Push((cpu.H << 8) | cpu.L);
            break;
        case 0xF5: // PUSH AF
            Stack_Push((cpu.A << 8) | cpu.F);
            break;

        case 0xC1: { // POP BC
            uint16_t val = Stack_Pop();
            cpu.B = (val >> 8) & 0xFF;
            cpu.C = val & 0xFF;
            break;
        }
        case 0xD1: { // POP DE
            uint16_t val = Stack_Pop();
            cpu.D = (val >> 8) & 0xFF;
            cpu.E = val & 0xFF;
            break;
        }
        case 0xE1: { // POP HL
            uint16_t val = Stack_Pop();
            cpu.H = (val >> 8) & 0xFF;
            cpu.L = val & 0xFF;
            break;
        }
        case 0xF1: { // POP AF
            uint16_t val = Stack_Pop();
            cpu.A = (val >> 8) & 0xFF;
            cpu.F = val & 0xFF;
            break;
        }

        case 0xCD: { // CALL nn
            uint16_t low = Bus_Read(cpu.PC++);
            uint16_t high = Bus_Read(cpu.PC++);
            uint16_t dest = (high << 8) | low;
            Stack_Push(cpu.PC); // Guarda dirección de retorno
            cpu.PC = dest;      // Salta
            break;
        }

        case 0xC9: // RET
            cpu.PC = Stack_Pop();
            break;

        // --- ARITMÉTICA Y LÓGICA (ALU) ---

        case 0x87: // ADD A, A
        case 0x80: // ADD A, B
        case 0x81: // ADD A, C
        {
            uint8_t val = 0;
            if (opcode == 0x87) val = cpu.A;
            if (opcode == 0x80) val = cpu.B;
            if (opcode == 0x81) val = cpu.C;

            uint16_t res = cpu.A + val;
            // Banderas simplificadas (Z, C, N)
            cpu.F = 0;
            if ((res & 0xFF) == 0) cpu.F |= FLAG_Z;
            if (res > 0xFF) cpu.F |= FLAG_C; // Acarreo
            cpu.F &= ~FLAG_N; // Reset N (es suma)
            cpu.A = (uint8_t)res;
            break;
        }

        case 0xA7: // AND A
        case 0xA0: // AND B
        case 0xA1: // AND C
        {
            uint8_t val = (opcode==0xA7)?cpu.A : (opcode==0xA0)?cpu.B : cpu.C;
            cpu.A &= val;
            update_flags_logic(cpu.A);
            cpu.F |= FLAG_H; // H setea a 1 en AND (manual Z80)
            break;
        }

        case 0xB7: // OR A
        case 0xB0: // OR B
        case 0xB1: // OR C
        {
            uint8_t val = (opcode==0xB7)?cpu.A : (opcode==0xB0)?cpu.B : cpu.C;
            cpu.A |= val;
            update_flags_logic(cpu.A);
            break;
        }

        case 0xAF: // XOR A (Forma rápida de poner A=0)
            cpu.A ^= cpu.A;
            update_flags_logic(cpu.A);
            break;
				// --- INTERCAMBIO (EXCHANGE) ---
        case 0xEB: { // EX DE, HL
            // Intercambia los 16 bits de DE con HL
            uint8_t temp;
            temp = cpu.D; cpu.D = cpu.H; cpu.H = temp;
            temp = cpu.E; cpu.E = cpu.L; cpu.L = temp;
            break;
        }

        // --- INCREMENTOS DE 8 BITS (INC r) ---
        // Afectan banderas: S, Z, H, P/V, N. NO afectan C.
        case 0x04: cpu.B++; update_z(cpu.B); cpu.F &= ~FLAG_N; break; // INC B
        case 0x0C: cpu.C++; update_z(cpu.C); cpu.F &= ~FLAG_N; break; // INC C
        case 0x14: cpu.D++; update_z(cpu.D); cpu.F &= ~FLAG_N; break; // INC D
        case 0x1C: cpu.E++; update_z(cpu.E); cpu.F &= ~FLAG_N; break; // INC E
        case 0x24: cpu.H++; update_z(cpu.H); cpu.F &= ~FLAG_N; break; // INC H
        case 0x2C: cpu.L++; update_z(cpu.L); cpu.F &= ~FLAG_N; break; // INC L
        // 0x3C INC A ya lo tenías
        
        // --- DECREMENTOS DE 8 BITS (DEC r) ---
        // Afectan banderas, N se pone a 1 (Resta).
        case 0x05: cpu.B--; update_z(cpu.B); cpu.F |= FLAG_N; break; // DEC B
        case 0x0D: cpu.C--; update_z(cpu.C); cpu.F |= FLAG_N; break; // DEC C
        case 0x15: cpu.D--; update_z(cpu.D); cpu.F |= FLAG_N; break; // DEC D
        case 0x1D: cpu.E--; update_z(cpu.E); cpu.F |= FLAG_N; break; // DEC E
        case 0x25: cpu.H--; update_z(cpu.H); cpu.F |= FLAG_N; break; // DEC H
        case 0x2D: cpu.L--; update_z(cpu.L); cpu.F |= FLAG_N; break; // DEC L
        case 0x3D: cpu.A--; update_z(cpu.A); cpu.F |= FLAG_N; break; // DEC A

        // --- RESTA (SUB A, r) ---
        case 0x90: // SUB B
        case 0x91: // SUB C
        case 0x92: // SUB D
        case 0x93: // SUB E
        case 0x94: // SUB H
        case 0x95: // SUB L
        case 0x97: // SUB A
        {
            uint8_t val = 0;
            switch(opcode) {
                case 0x90: val = cpu.B; break;
                case 0x91: val = cpu.C; break;
                case 0x92: val = cpu.D; break;
                case 0x93: val = cpu.E; break;
                case 0x94: val = cpu.H; break;
                case 0x95: val = cpu.L; break;
                case 0x97: val = cpu.A; break;
            }
            uint16_t res = cpu.A - val;
            
            // Banderas
            cpu.F = FLAG_N; // N=1 (Resta)
            if ((res & 0xFF) == 0) cpu.F |= FLAG_Z;
            if (cpu.A < val) cpu.F |= FLAG_C; // Borrow/Carry
            // (Simplificado: faltan H y P/V exactos del manual)
            
            cpu.A = (uint8_t)res;
            break;
        }

        // --- SALTOS RELATIVOS CONDICIONALES (JR cc, e) ---
        // Vitales para bucles cortos y eficientes
        case 0x30: { // JR NC, e (Jump Relative No Carry)
            int8_t offset = (int8_t)Bus_Read(cpu.PC++);
            if (!(cpu.F & FLAG_C)) cpu.PC += offset;
            break;
        }
        case 0x38: { // JR C, e (Jump Relative Carry)
            int8_t offset = (int8_t)Bus_Read(cpu.PC++);
            if (cpu.F & FLAG_C) cpu.PC += offset;
            break;
        }
        case 0x28: { // JR Z, e (Jump Relative Zero)
            int8_t offset = (int8_t)Bus_Read(cpu.PC++);
            if (cpu.F & FLAG_Z) cpu.PC += offset;
            break;
        }
        
        // --- EL BUCLE MÁGICO DEL Z80 ---
        case 0x10: { // DJNZ, e (Decrement B, Jump Non Zero)
            // Instrucción favorita de los programadores de juegos:
            // Decrementa B y salta si B no es 0. Hace bucles en 1 sola instrucción.
            int8_t offset = (int8_t)Bus_Read(cpu.PC++);
            cpu.B--;
            if (cpu.B != 0) cpu.PC += offset;
            break;
        }
				case 0xCB: { 
            // Leemos el SIGUIENTE byte que define la operación real
            uint8_t cb_opcode = Bus_Read(cpu.PC++); 
            
            // Extraemos el registro afectado (los últimos 3 bits suelen indicar el registro)
            // 0=B, 1=C, 2=D, 3=E, 4=H, 5=L, 6=(HL), 7=A
            uint8_t reg_idx = cb_opcode & 0x07;
            uint8_t val = 0;
            
            // 1. LEER EL VALOR DEL REGISTRO
            // (Nota: Simplificado para registros directos. (HL) requeriría leer RAM)
            switch(reg_idx) {
                case 0: val = cpu.B; break;
                case 1: val = cpu.C; break;
                case 2: val = cpu.D; break;
                case 3: val = cpu.E; break;
                case 4: val = cpu.H; break;
                case 5: val = cpu.L; break;
                case 6: val = Bus_Read((cpu.H<<8)|cpu.L); break; // (HL)
                case 7: val = cpu.A; break;
            }

            // 2. EJECUTAR LA OPERACIÓN CB
            // Los bits 3-7 del opcode dicen qué operación es
            if ((cb_opcode & 0xF8) == 0x00) { // RLC (Rotate Left Circular)
                uint8_t bit7 = (val & 0x80) >> 7;
                val = (val << 1) | bit7;
                
                // Banderas
                cpu.F = 0;
                if(val == 0) cpu.F |= FLAG_Z;
                if(bit7) cpu.F |= FLAG_C; // Carry es el bit que salió
                cpu.F |= FLAG_P; // (Paridad simplificada: Par)
            }
            else if ((cb_opcode & 0xC0) == 0x40) { // BIT b, r
                // Comprueba si un bit específico es 0
                uint8_t bit_to_test = (cb_opcode >> 3) & 0x07;
                if (!(val & (1 << bit_to_test))) {
                    cpu.F |= FLAG_Z; // Z=1 si el bit es 0
                } else {
                    cpu.F &= ~FLAG_Z;
                }
                cpu.F |= FLAG_H; // H siempre 1 en BIT
                cpu.F &= ~FLAG_N;
                // NOTA: BIT no escribe el valor de vuelta, solo toca banderas.
                // Usamos 'break' aquí para no sobrescribir el registro abajo.
                break; 
            }
						else if ((cb_opcode & 0xF8) == 0x08) { // RRC (Rotate Right Circular)
                // El bit 0 pasa al Carry y también rota al bit 7
                uint8_t bit0 = val & 0x01;
                val = (val >> 1) | (bit0 << 7);
                
                // Banderas
                cpu.F = 0;
                if(val == 0) cpu.F |= FLAG_Z;
                if(bit0) cpu.F |= FLAG_C; // El bit que salió
                cpu.F |= FLAG_P; 
            }
            
            // 3. ESCRIBIR EL RESULTADO DE VUELTA
            switch(reg_idx) {
                case 0: cpu.B = val; break;
                case 1: cpu.C = val; break;
                case 2: cpu.D = val; break;
                case 3: cpu.E = val; break;
                case 4: cpu.H = val; break;
                case 5: cpu.L = val; break;
                case 6: Bus_Write((cpu.H<<8)|cpu.L, val); break;
                case 7: cpu.A = val; break;
            }
            break;
        }
				case 0x06: // LD B, n
            cpu.B = Bus_Read(cpu.PC++);
            break;

        case 0x0E: // LD C, n
            cpu.C = Bus_Read(cpu.PC++);
            break;

        case 0x16: // LD D, n
            cpu.D = Bus_Read(cpu.PC++);
            break;

        case 0x1E: // LD E, n
            cpu.E = Bus_Read(cpu.PC++);
            break;

        case 0x26: // LD H, n
            cpu.H = Bus_Read(cpu.PC++);
            break;

        case 0x2E: // LD L, n
            cpu.L = Bus_Read(cpu.PC++);
            break;
				// --- MATEMÁTICAS CON ACARREO (ADC A, r) y (SBC A, r) ---
        // ADC (Add with Carry): A = A + r + Carry
        case 0x88: case 0x89: case 0x8A: case 0x8B: case 0x8C: case 0x8D: case 0x8F: // ADC A, r
        case 0xCE: // ADC A, n (Inmediato)
        {
            uint8_t val = 0;
            if(opcode == 0xCE) val = Bus_Read(cpu.PC++);
            else {
                switch(opcode & 0x07) {
                    case 0: val = cpu.B; break; case 1: val = cpu.C; break;
                    case 2: val = cpu.D; break; case 3: val = cpu.E; break;
                    case 4: val = cpu.H; break; case 5: val = cpu.L; break;
                    case 7: val = cpu.A; break;
                }
            }
            
            uint16_t carry_in = (cpu.F & FLAG_C) ? 1 : 0;
            uint16_t res = cpu.A + val + carry_in;
            
            cpu.F = 0;
            if ((res & 0xFF) == 0) cpu.F |= FLAG_Z;
            if (res > 0xFF) cpu.F |= FLAG_C;
            // (Simplificado: faltan H y P/V exactos, pero esto funciona para propósitos generales)
            cpu.A = (uint8_t)res;
            break;
        }

        // SBC (Subtract with Carry): A = A - r - Carry
        case 0x98: case 0x99: case 0x9A: case 0x9B: case 0x9C: case 0x9D: case 0x9F: // SBC A, r
        case 0xDE: // SBC A, n
        {
            uint8_t val = 0;
            if(opcode == 0xDE) val = Bus_Read(cpu.PC++);
            else {
                switch(opcode & 0x07) {
                    case 0: val = cpu.B; break; case 1: val = cpu.C; break;
                    case 2: val = cpu.D; break; case 3: val = cpu.E; break;
                    case 4: val = cpu.H; break; case 5: val = cpu.L; break;
                    case 7: val = cpu.A; break;
                }
            }
            
            uint16_t carry_in = (cpu.F & FLAG_C) ? 1 : 0;
            uint16_t res = cpu.A - val - carry_in;
            
            cpu.F = FLAG_N; // Resta
            if ((res & 0xFF) == 0) cpu.F |= FLAG_Z;
            if (res > 0xFF) cpu.F |= FLAG_C; // Borrow
            cpu.A = (uint8_t)res;
            break;
        }
        
        // --- LÓGICA INMEDIATA (AND n, OR n, XOR n) ---
        // Antes solo tenías con registros. Esto permite "AND 0Fh", etc.
        case 0xE6: { // AND n
            cpu.A &= Bus_Read(cpu.PC++);
            update_flags_logic(cpu.A); cpu.F |= FLAG_H;
            break;
        }
        case 0xF6: { // OR n
            cpu.A |= Bus_Read(cpu.PC++);
            update_flags_logic(cpu.A);
            break;
        }
        case 0xEE: { // XOR n
            cpu.A ^= Bus_Read(cpu.PC++);
            update_flags_logic(cpu.A);
            break;
        }
        
        // --- XOR CON REGISTROS (XOR r) ---
        // Ya tenías XOR A (0xAF), aquí añadimos el resto (0xA8 - 0xAF)
        case 0xA8: case 0xA9: case 0xAA: case 0xAB: case 0xAC: case 0xAD: 
        {
            uint8_t val = 0;
            switch(opcode & 0x07) {
                case 0: val = cpu.B; break; case 1: val = cpu.C; break;
                case 2: val = cpu.D; break; case 3: val = cpu.E; break;
                case 4: val = cpu.H; break; case 5: val = cpu.L; break;
            }
            cpu.A ^= val;
            update_flags_logic(cpu.A);
            break;
        }
				// --- INSTRUCCIONES EXTENDIDAS (Prefijo ED) ---
        case 0xED: {
            uint8_t ed_op = Bus_Read(cpu.PC++);
            switch(ed_op) {
                case 0xB0: { // LDIR (Load, Increment, Repeat)
                    // 1. Mueve un byte de (HL) a (DE)
                    uint16_t hl = (cpu.H << 8) | cpu.L;
                    uint16_t de = (cpu.D << 8) | cpu.E;
                    uint16_t bc = (cpu.B << 8) | cpu.C;
                    
                    uint8_t val = Bus_Read(hl);
                    Bus_Write(de, val);
                    
                    // 2. Incrementa punteros y decrementa contador
                    hl++; de++; bc--;
                    
                    // 3. Guardar registros actualizados
                    cpu.H = (hl >> 8) & 0xFF; cpu.L = hl & 0xFF;
                    cpu.D = (de >> 8) & 0xFF; cpu.E = de & 0xFF;
                    cpu.B = (bc >> 8) & 0xFF; cpu.C = bc & 0xFF;
                    
                    // 4. Banderas (H=0, N=0, P=0)
                    cpu.F &= ~(FLAG_H | FLAG_N | FLAG_P);
                    
                    // 5. ¿Repetir?
                    if (bc != 0) {
                        cpu.F |= FLAG_P; // P/V indica que falta copiar
                        // TRUCO DE EMULACIÓN:
                        // Retrocedemos el PC 2 bytes para volver a ejecutar la instrucción 0xED 0xB0.
                        // Esto permite que las interrupciones ocurran durante transferencias largas.
                        cpu.PC -= 2; 
                    }
                    break;
                }
                default:
                    // Ignorar otros ED por ahora
                    break;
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