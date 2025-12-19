#include <stdint.h>
#include "clock.h"
#include "tm4c1294ncpdt.h"

// Definimos la frecuencia base del VCO en 480 MHz según datasheet
#define FXTAL 25000000
#define Q 0
#define N 4
#define MINT 96
#define MFRAC 0

// Cálculo teórico de la frecuencia del sistema para ajustar los Wait States
#define SYSCLK_CALC ((FXTAL/((Q+1)*(N+1))) * (MINT + (MFRAC/1024))) / (PSYSDIV+1)

void PLL_Init(void) {
    uint32_t timeout;

    // 1. Configurar Osciladores
    SYSCTL_RSCLKCFG_R &= ~SYSCTL_RSCLKCFG_USEPLL; // Apagar uso de PLL temporalmente para configurar
    
    // Encender oscilador principal (MOSC)
    SYSCTL_MOSCCTL_R &= ~(SYSCTL_MOSCCTL_NOXTAL | SYSCTL_MOSCCTL_PWRDN);
    
    // Esperar a que el MOSC se estabilice
    while((SYSCTL_RIS_R & SYSCTL_RIS_MOSCPUPRIS) == 0){}; 
        
    // Seleccionar MOSC como fuente de reloj temporal
    SYSCTL_RSCLKCFG_R = (SYSCTL_RSCLKCFG_R & ~(0x0F000000 | SYSCTL_RSCLKCFG_OSCSRC_M)) | 
                        (0x03000000) |             
                        SYSCTL_RSCLKCFG_OSCSRC_MOSC;
    
    // Configurar fuente de reloj para modo Deep Sleep
    SYSCTL_DSCLKCFG_R = (SYSCTL_DSCLKCFG_R & ~SYSCTL_DSCLKCFG_DSOSCSRC_M) | SYSCTL_DSCLKCFG_DSOSCSRC_MOSC;                                                                    

    // 2. Configurar PLL (fVCO = 480 MHz)
    // Se cargan los valores M, N y Q calculados para obtener la frecuencia base
    SYSCTL_PLLFREQ0_R = (SYSCTL_PLLFREQ0_R & ~SYSCTL_PLLFREQ0_MFRAC_M) + (MFRAC << SYSCTL_PLLFREQ0_MFRAC_S) |
                        (SYSCTL_PLLFREQ0_R & ~SYSCTL_PLLFREQ0_MINT_M) + (MINT << SYSCTL_PLLFREQ0_MINT_S);

    SYSCTL_PLLFREQ1_R = (SYSCTL_PLLFREQ1_R & ~SYSCTL_PLLFREQ1_Q_M) + (Q << SYSCTL_PLLFREQ1_Q_S) |
                        (SYSCTL_PLLFREQ1_R & ~SYSCTL_PLLFREQ1_N_M) + (N << SYSCTL_PLLFREQ1_N_S);    
    
    SYSCTL_PLLFREQ0_R |= SYSCTL_PLLFREQ0_PLLPWR; // Encender el PLL
    SYSCTL_RSCLKCFG_R |= SYSCTL_RSCLKCFG_NEWFREQ; // Aplicar nueva configuración de frecuencia

    // 3. Configurar Flash Wait States (MEMTIM0)
    // Importante: Al aumentar la velocidad del reloj (SysClk), la memoria Flash puede no responder a tiempo.
    // Insertamos "tiempos de espera" según la velocidad calculada para evitar errores de lectura.
    if (SYSCLK_CALC < 16000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x0<<22) | (0x0<<21) | (0x0<<16) | (0x0<<6) | (0x0<<5) | (0x0);
    } else if(SYSCLK_CALC == 16000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x0<<22) | (0x1<<21) | (0x0<<16) | (0x0<<6) | (0x1<<5) | (0x0);
    } else if (SYSCLK_CALC <= 40000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x2<<22) | (0x0<<21) | (0x1<<16) | (0x2<<6) | (0x0<<5) | (0x1);
    } else if (SYSCLK_CALC <= 60000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x3<<22) | (0x0<<21) | (0x2<<16) | (0x3<<6) | (0x0<<5) | (0x2);
    } else if (SYSCLK_CALC <= 80000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x4<<22) | (0x0<<21) | (0x3<<16) | (0x4<<6) | (0x0<<5) | (0x3);    
    } else if (SYSCLK_CALC <= 100000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x5<<22) | (0x0<<21) | (0x4<<16) | (0x5<<6) | (0x0<<5) | (0x4);
    } else if (SYSCLK_CALC <= 120000000) {
        SYSCTL_MEMTIM0_R = (SYSCTL_MEMTIM0_R & ~0x03EF03EF) | (0x6<<22) | (0x0<<21) | (0x5<<16) | (0x6<<6) | (0x0<<5) | (0x5);
    } else {                            
        return; // Frecuencia fuera de rango soportado
    }
    
    // 4. Esperar a que el PLL se "enganche" (Lock) a la frecuencia objetivo
    timeout = 0;
    while(((SYSCTL_PLLSTAT_R & SYSCTL_PLLSTAT_LOCK) == 0) && (timeout < 0xFFFF)){
        timeout++;
    }
    if(timeout == 0xFFFF) return; // Si falla el Lock, salimos por seguridad
    
    // 5. Activar SysClk final
    // Usamos el divisor PSYSDIV para bajar de 480MHz a la velocidad deseada (ej. 120MHz)
    SYSCTL_RSCLKCFG_R = (SYSCTL_RSCLKCFG_R & ~SYSCTL_RSCLKCFG_PSYSDIV_M) | 
                        (PSYSDIV & SYSCTL_RSCLKCFG_PSYSDIV_M) |
                        SYSCTL_RSCLKCFG_MEMTIMU | // Actualizar timings de memoria
                        SYSCTL_RSCLKCFG_USEPLL;   // Switch final al PLL
}