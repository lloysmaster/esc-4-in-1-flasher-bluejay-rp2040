/* Errores de configuracion detectados al compilar */
#ifndef PINS_CHECK_H
#define PINS_CHECK_H
#include "config.h"

#define PIN_OK(p) ((p) >= 0 && (p) <= 29 && (p) != LED_PIN)

_Static_assert(MOTOR_COUNT >= 1 && MOTOR_COUNT <= 4, "MOTOR_COUNT debe ser 1..4");
_Static_assert(PIN_OK(MOTOR1_PIN), "MOTOR1_PIN invalido (0..29 y distinto de LED_PIN)");
#if MOTOR_COUNT >= 2
_Static_assert(PIN_OK(MOTOR2_PIN), "MOTOR2_PIN invalido");
_Static_assert(MOTOR2_PIN != MOTOR1_PIN, "MOTOR2_PIN repetido");
#endif
#if MOTOR_COUNT >= 3
_Static_assert(PIN_OK(MOTOR3_PIN), "MOTOR3_PIN invalido");
_Static_assert(MOTOR3_PIN != MOTOR1_PIN && MOTOR3_PIN != MOTOR2_PIN, "MOTOR3_PIN repetido");
#endif
#if MOTOR_COUNT >= 4
_Static_assert(PIN_OK(MOTOR4_PIN), "MOTOR4_PIN invalido");
_Static_assert(MOTOR4_PIN != MOTOR1_PIN && MOTOR4_PIN != MOTOR2_PIN &&
               MOTOR4_PIN != MOTOR3_PIN, "MOTOR4_PIN repetido");
#endif
#endif
