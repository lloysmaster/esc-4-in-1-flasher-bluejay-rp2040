/* HAL simulada: tiempo virtual + 4 ESC con un modelo del bootloader BLHeli.
 * Comunica con las pruebas por stdin/stdout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <unistd.h>

#include "config.h"
#include "hal.h"
#include "msp.h"

static uint32_t now = 0xFFFFF000u; /* fuerza el desborde del contador */
static int jitter;
uint32_t hal_micros(void) { return now += 1; }
void hal_delay_ms(uint32_t ms) { now += ms * 1000; }
void hal_led(bool on) { (void)on; }
void hal_uid(uint8_t o[12]) { memset(o, 0xAB, 12); }

typedef struct {
    bool is_out, level;
    /* captura de lo que transmite el programador */
    uint32_t edge_t[8000]; bool edge_v[8000]; int edges;
    /* respuesta del ESC */
    uint8_t tx[300]; int tx_len; uint32_t tx_start;
    /* bootloader */
    bool connected; uint16_t addr; uint8_t buf[256]; int want_buf, buf_len;
    uint8_t flash[0x2000];
} esc_t;

static esc_t escs[4];
static const unsigned pins[4] = {MOTOR1_PIN, MOTOR2_PIN, MOTOR3_PIN, MOTOR4_PIN};

static esc_t *by_pin(unsigned p)
{
    for (int i = 0; i < MOTOR_COUNT; i++) if (pins[i] == p) return &escs[i];
    fprintf(stderr, "pin no configurado %u\n", p); exit(2);
}

static uint16_t crc16(const uint8_t *d, int n)
{
    uint16_t c = 0;
    for (int i = 0; i < n; i++) { c ^= d[i]; for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1; }
    return c;
}

static void answer(esc_t *e, const uint8_t *d, int n, int ack, uint32_t delay)
{
    e->tx_len = 0;
    if (n) { memcpy(e->tx, d, n); e->tx_len = n; }
    if (n && e->connected) { uint16_t c = crc16(d, n); e->tx[e->tx_len++] = c & 0xFF; e->tx[e->tx_len++] = c >> 8; }
    e->tx[e->tx_len++] = ack;
    e->tx_start = now + delay;
}

static void bootloader(esc_t *e, uint8_t *f, int n)
{
    if (n == 17 && !memcmp(f + 9, "BLHeli", 6)) {
        const uint8_t id[8] = {'4','7','1','c', 0xE8, 0xB2, 6, 1};
        e->connected = false; answer(e, id, 8, 0x30, 200); e->connected = true; return;
    }
    if (!e->connected) return;
    if (n < 3 || crc16(f, n - 2) != (f[n-2] | f[n-1] << 8)) { answer(e, 0, 0, 0xC2, 100); return; }
    n -= 2;
    if (e->want_buf) {
        if (n != e->want_buf) { fprintf(stderr, "buffer %d != %d\n", n, e->want_buf); exit(2); }
        memcpy(e->buf, f, n); e->buf_len = n; e->want_buf = 0; answer(e, 0, 0, 0x30, 100); return;
    }
    switch (f[0]) {
    case 0x00: e->connected = false; break;
    case 0xFF: e->addr = f[2] << 8 | f[3]; answer(e, 0, 0, 0x30, 100); break;
    case 0xFE: e->want_buf = f[2] << 8 | f[3]; break;
    case 0x01: for (int i = 0; i < e->buf_len; i++) e->flash[(e->addr + i) & 0x1FFF] &= e->buf[i];
               answer(e, 0, 0, 0x30, 15000); break;
    case 0x02: memset(&e->flash[e->addr & 0x1E00], 0xFF, 512); answer(e, 0, 0, 0x30, 30000); break;
    case 0x03: { int c = f[1] ? f[1] : 256; uint8_t t[256];
               for (int i = 0; i < c; i++) t[i] = e->flash[(e->addr + i) & 0x1FFF];
               answer(e, t, c, 0x30, 100); } break;
    default: answer(e, 0, 0, 0xC1, 100);
    }
}

/* Decodificador UART independiente: muestrea en el centro de cada bit */
static bool level_at(esc_t *e, uint32_t t)
{
    bool v = true;
    for (int i = 0; i < e->edges && (int32_t)(t - e->edge_t[i]) >= 0; i++) v = e->edge_v[i];
    return v;
}

static void decode(esc_t *e)
{
    uint8_t f[300]; int n = 0; int i = 0;
    uint32_t end_prev = 0; bool first = true;
    while (i < e->edges) {
        if (e->edge_v[i] || (!first && (int32_t)(e->edge_t[i] - end_prev) < 0)) { i++; continue; }
        uint32_t s = e->edge_t[i]; uint8_t b = 0;
        for (int k = 0; k < 8; k++) if (level_at(e, s + 78 + 52 * k)) b |= 1 << k;
        if (!level_at(e, s + 494)) { fprintf(stderr, "error de trama TX\n"); exit(2); }
        f[n++] = b; end_prev = s + 494; first = false; i++;
    }
    e->edges = 0;
    if (n) bootloader(e, f, n);
}

static void record(esc_t *e, bool v)
{
    if (e->edges >= 8000) { fprintf(stderr, "demasiados flancos\n"); exit(2); }
    e->edge_t[e->edges] = now; e->edge_v[e->edges++] = v; e->level = v;
}

void hal_pin_output(unsigned p, bool v) { esc_t *e = by_pin(p); if (!e->is_out) e->edges = 0; e->is_out = true; record(e, v); }
void hal_pin_write(unsigned p, bool v) { esc_t *e = by_pin(p); if (e->is_out) record(e, v); }
void hal_pin_input_pullup(unsigned p)
{
    esc_t *e = by_pin(p);
    if (e->is_out) { e->is_out = false; now += 52; if (e->level) decode(e); e->edges = 0; }
}

bool hal_pin_read(unsigned p)
{
    esc_t *e = by_pin(p);
    if (e->is_out) { fprintf(stderr, "lectura con salida activa\n"); exit(2); }
    int32_t dt = (int32_t)(now - e->tx_start);
    if (jitter) dt += rand() % (2 * jitter + 1) - jitter;
    if (!e->tx_len || dt < 0) return true;
    int byte = dt / 520, bit = (dt % 520) / 52;
    if (byte >= e->tx_len) return true;
    if (bit == 0) return false;
    if (bit == 9) return true;
    return (e->tx[byte] >> (bit - 1)) & 1;
}

static bool eof;
int hal_usb_read(uint32_t timeout_us)
{
    struct pollfd p = {0, POLLIN, 0};
    uint8_t c;
    if (poll(&p, 1, timeout_us / 1000 + 20) <= 0) { now += timeout_us; return -1; }
    if (read(0, &c, 1) != 1) { eof = true; return -1; }
    return c;
}
bool hal_usb_connected(void) { return !eof; }
void hal_usb_write(const uint8_t *d, int n) { if (write(1, d, n) != n) exit(3); }

int main(void)
{
    jitter = getenv("JITTER") ? atoi(getenv("JITTER")) : 0;
    for (int i = 0; i < 4; i++) {
        memset(escs[i].flash, 0xFF, sizeof(escs[i].flash));
        escs[i].flash[0x1A00] = i + 1;
    }
    while (!eof) { int c = hal_usb_read(10000); if (c >= 0) msp_feed(c); }
    return 0;
}
