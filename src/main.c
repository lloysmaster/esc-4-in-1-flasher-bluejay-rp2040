/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"

#include "esc_bus.h"
#include "hal.h"
#include "msp.h"
#include "pins_check.h"

/*
 * El protocolo corre en el nucleo 1. Las interrupciones del USB quedan en el
 * nucleo 0 y no alteran los tiempos de la UART por software.
 */
static void app_core(void)
{
    for (;;) {
        int c = hal_usb_read(10000);
        if (c >= 0) {
            msp_feed((uint8_t)c);
        }
    }
}

int main(void)
{
    const uint pins[] = {MOTOR1_PIN, MOTOR2_PIN, MOTOR3_PIN, MOTOR4_PIN};
    for (int i = 0; i < MOTOR_COUNT; i++) {
        gpio_init(pins[i]);
    }
    esc_bus_release();

#if LED_PIN >= 0
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
#endif

    stdio_init_all();
    multicore_launch_core1(app_core);

    for (;;) {
        __wfi();
    }
}
