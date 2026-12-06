/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <string.h>

#include "hardware/gpio.h"
#include "pico/stdio_usb.h"
#include "pico/stdlib.h"
#include "pico/unique_id.h"

#include "hal.h"
#include "pins_check.h"

uint32_t hal_micros(void) { return time_us_32(); }
void hal_delay_ms(uint32_t ms) { sleep_ms(ms); }

void hal_pin_input_pullup(unsigned pin)
{
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
}

void hal_pin_output(unsigned pin, bool level)
{
    gpio_put(pin, level); /* nivel antes de habilitar la salida: sin glitches */
    gpio_set_dir(pin, GPIO_OUT);
}

void hal_pin_write(unsigned pin, bool level) { gpio_put(pin, level); }
bool hal_pin_read(unsigned pin) { return gpio_get(pin); }

int hal_usb_read(uint32_t timeout_us)
{
    int c = getchar_timeout_us(timeout_us);
    return c < 0 ? -1 : c;
}

void hal_usb_write(const uint8_t *data, int len)
{
    stdio_put_string((const char *)data, len, false, false);
    stdio_flush();
}

bool hal_usb_connected(void) { return stdio_usb_connected(); }

void hal_led(bool on)
{
#if LED_PIN >= 0
    gpio_put(LED_PIN, on);
#else
    (void)on;
#endif
}

void hal_uid(uint8_t out[12])
{
    pico_unique_board_id_t id;
    pico_get_unique_board_id(&id);
    memset(out, 0, 12);
    memcpy(out, id.id, sizeof(id.id));
}
