/*
 * CONFIGURACION - edita este archivo ANTES de compilar.
 *
 * Los numeros son GPIO del RP2040 (GP0..GP29), NO el numero fisico del pin
 * de la placa. Ejemplo: GP2 es el pin fisico 4 de la Raspberry Pi Pico.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* Cantidad de ESC (4 para un 4 en 1; se admite de 1 a 4) */
#ifndef MOTOR_COUNT
#define MOTOR_COUNT 4
#endif

/* GPIO conectado a la entrada de senal de cada ESC */
#ifndef MOTOR1_PIN
#define MOTOR1_PIN 18
#endif
#ifndef MOTOR2_PIN
#define MOTOR2_PIN 19
#endif
#ifndef MOTOR3_PIN
#define MOTOR3_PIN 20
#endif
#ifndef MOTOR4_PIN
#define MOTOR4_PIN 21
#endif

/* LED de actividad. 25 = LED de la Pico original. -1 = sin LED (Pico W) */
#ifndef LED_PIN
#define LED_PIN 25
#endif

#endif
