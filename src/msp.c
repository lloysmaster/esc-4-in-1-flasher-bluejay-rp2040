/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <string.h>

#include "four_way.h"
#include "hal.h"
#include "msp.h"
#include "pins_check.h"

enum {
    MSP_API_VERSION = 1,
    MSP_FC_VARIANT = 2,
    MSP_FC_VERSION = 3,
    MSP_BOARD_INFO = 4,
    MSP_BUILD_INFO = 5,
    MSP_FEATURE_CONFIG = 36,
    MSP_STATUS = 101,
    MSP_MOTOR = 104,
    MSP_BATTERY_STATE = 130,
    MSP_UID = 160,
    MSP_SET_PASSTHROUGH = 245,
};

static void send(uint8_t cmd, const uint8_t *data, uint8_t len, char direction)
{
    uint8_t frame[64];
    int n = 0;
    frame[n++] = '$';
    frame[n++] = 'M';
    frame[n++] = (uint8_t)direction;
    frame[n++] = len;
    frame[n++] = cmd;
    uint8_t sum = len ^ cmd;
    for (int i = 0; i < len; i++) {
        frame[n++] = data[i];
        sum ^= data[i];
    }
    frame[n++] = sum;
    hal_usb_write(frame, n);
}

static void handle(uint8_t cmd, const uint8_t *in, uint8_t in_len)
{
    uint8_t d[32];
    uint8_t n = 0;
    memset(d, 0, sizeof(d));

    switch (cmd) {
    case MSP_API_VERSION:
        d[1] = 1; /* API 1.42 */
        d[2] = 42;
        n = 3;
        break;
    case MSP_FC_VARIANT:
        memcpy(d, "BTFL", 4);
        n = 4;
        break;
    case MSP_FC_VERSION:
        d[0] = 4;
        d[1] = 2;
        n = 3;
        break;
    case MSP_BOARD_INFO:
        memcpy(d, "R2040", 4);
        n = 6;
        break;
    case MSP_BUILD_INFO:
        memcpy(d, __DATE__, 11);
        memcpy(d + 11, __TIME__, 8);
        memcpy(d + 19, "0000000", 7);
        n = 26;
        break;
    case MSP_FEATURE_CONFIG:
        n = 4;
        break;
    case MSP_STATUS:
        /* Bit 2 (RX_FAILSAFE): "radio apagada", requisito para leer los ESC */
        d[16] = 0;
        d[17] = 1 << 2;
        n = 22;
        break;
    case MSP_MOTOR:
        /* 8 valores de 16 bits; distinto de cero = motor presente */
        for (int i = 0; i < MOTOR_COUNT; i++) {
            d[i * 2] = 1000 & 0xFF;
            d[i * 2 + 1] = 1000 >> 8;
        }
        n = 16;
        break;
    case MSP_BATTERY_STATE:
        n = 11; /* no se mide la bateria */
        break;
    case MSP_UID:
        hal_uid(d);
        n = 12;
        break;
    case MSP_SET_PASSTHROUGH:
        /* Solo el modo ESC 4way (sin parametros o 0xFF) */
        if (in_len == 0 || in[0] == 0xFF) {
            d[0] = MOTOR_COUNT;
            send(cmd, d, 1, '>');
            four_way_run();
            return;
        }
        n = 1;
        break;
    default:
        /* Incluye MSP_SET_MOTOR: este programador no hace girar motores */
        send(cmd, d, 0, '!');
        return;
    }
    send(cmd, d, n, '>');
}

void msp_feed(uint8_t byte)
{
    static enum { S_DOLLAR, S_M, S_DIR, S_LEN, S_CMD, S_DATA, S_SUM } state;
    static uint8_t len, cmd, pos, sum, data[255];

    switch (state) {
    case S_DOLLAR:
        state = byte == '$' ? S_M : S_DOLLAR;
        break;
    case S_M:
        state = byte == 'M' ? S_DIR : S_DOLLAR;
        break;
    case S_DIR:
        state = byte == '<' ? S_LEN : S_DOLLAR;
        break;
    case S_LEN:
        len = sum = byte;
        pos = 0;
        state = S_CMD;
        break;
    case S_CMD:
        cmd = byte;
        sum ^= byte;
        state = len ? S_DATA : S_SUM;
        break;
    case S_DATA:
        data[pos++] = byte;
        sum ^= byte;
        if (pos == len) {
            state = S_SUM;
        }
        break;
    case S_SUM:
        state = S_DOLLAR;
        if (byte == sum) {
            handle(cmd, data, len);
        }
        break;
    }
}
