# T80 Spectrum - Emulador Z80 para Tiva C 🚀

> **Estado:** 🚧 En desarrollo (Work in Progress)

Un emulador del clásico microprocesador Zilog Z80 desarrollado en lenguaje C para el microcontrolador **Texas Instruments Tiva C Series (TM4C1294NCPDT)**. Este proyecto tiene como visión a largo plazo sentar las bases para la emulación de un sistema completo (como el ZX Spectrum) directamente en hardware embebido.

## 📋 Tabla de Contenidos
- [Descripción General](#descripción-general)
- [Arquitectura del Proyecto](#arquitectura-del-proyecto)
- [Requisitos de Hardware](#requisitos-de-hardware)
- [Entorno de Desarrollo](#entorno-de-desarrollo)
- [Instalación y Uso](#instalación-y-uso)
- [Próximos Pasos](#próximos-pasos)

## 📖 Descripción General
Este proyecto implementa la lógica central de procesamiento del Z80 junto con el mapeo de sus periféricos básicos, aprovechando la potencia de procesamiento a bajo nivel del ARM Cortex-M4F integrado en la familia Tiva C. Está estructurado para ofrecer un control preciso sobre los buses de datos y direcciones en aplicaciones de sistemas embebidos.

## 🏗️ Arquitectura del Proyecto
El código está diseñado de manera altamente modular, separando la lógica de la CPU de los subsistemas de memoria y la interfaz de hardware:

- **`Devices/cpu.c` & `cpu.h`**: Núcleo principal del emulador del Z80 (Registros, ALU, decodificación de instrucciones).
- **`Devices/bus.c` & `bus.h`**: Interfaz principal del bus. Controla la multiplexación y el enrutamiento hacia la memoria RAM, ROM y periféricos de I/O.
- **`Devices/ram.c` & `rom.c`**: Emulación del mapa de memoria física.
- **`clock.c`**: Configuración de la frecuencia y los relojes del sistema del Tiva C.
- **`uart.c`**: Controlador para la comunicación serial, indispensable para telemetría y depuración por consola.

## 🔌 Requisitos de Hardware
- Tarjeta de desarrollo **Tiva™ C Series TM4C1294 Connected LaunchPad** (o placa de diseño propio basada en el MCU TM4C1294NCPDT).
- Cable Micro-USB para flasheo y depuración.

## 🛠️ Entorno de Desarrollo
El proyecto está preconfigurado para compilarse y depurarse fluidamente en el ecosistema de ARM:
- **IDE:** Keil µVision (MDK-ARM)
- Se incluyen los archivos de proyecto (`T80.uvprojx`, `T80.uvoptx`) para una importación directa.

## 🚀 Instalación y Uso
1. Clona o descarga este repositorio en tu entorno local.
2. Abre el archivo de proyecto `T80.uvprojx` directamente en Keil µVision.
3. Verifica que tienes instalados los *Device Family Packs* correspondientes a la serie TM4C129 de Texas Instruments.
4. Compila la solución completa (*Project -> Build Target* o `F7`).
5. Conecta la placa Tiva C mediante USB y presiona *Download* (`F8`) para grabar el firmware en la memoria flash.
6. Abre una terminal serial (como PuTTY o Tera Term) configurada en el puerto COM correspondiente a la Tiva C (generalmente a 115200 baudios) para interactuar o visualizar los registros de depuración mediante UART.

## 🛤️ Próximos Pasos (To-Do)
- [ ] Completar la implementación de opcodes (incluyendo instrucciones no documentadas del Z80).
- [ ] Optimizar la gestión de ciclos de reloj para lograr una sincronización perfecta (`cycle-accurate`).
- [ ] Integrar salida de video (por ejemplo, mediante SPI para pantallas TFT o un driver VGA rudimentario).
- [ ] Implementar la matriz de teclado para interacción del usuario.

---
*Desarrollado con el objetivo de explorar la arquitectura de sistemas retro sobre la eficiencia de los microcontroladores modernos.*
