// Copyright 2026 mgrenonville
// SPDX-License-Identifier: GPL-2.0-or-later
//
// ITON module transport for the Keychron K6, following the stock transport as
// reverse engineered for the K3 v2 (PR #501):
//   - SPI0 slave, 8 bit, MSB first, CPOL0/CPHA0, hardware SEL, IRQ prio 0
//   - A0 (out): MCU raises it to request a transfer, drops it after the last byte
//   - A1 (in) : high while the module is sending to the MCU
//   - TX: only byte 0 is preloaded; every SPI interrupt loads the next byte.
//         No FIFO pre-staging (which these modules ignore).
//   - RX: bytes clocked while A1 is high are collected; parsed when A1 drops.
// Implements QMK's "custom" Bluetooth driver.

#include <hal.h>
#include "wait.h"
#include "quantum.h"
#include "bluetooth.h"
#include "report.h"
#include "k6_bt.h"
#include <string.h>

#define K6BT_IRQ_PIN A0
#define K6BT_INT_PIN A1
#define K6BT_TX_TIMEOUT_MS 200
#define K6BT_MAX_FRAME 16

#define SPI0_IE_RXFIFOTH  (1u << 2)
#define SPI0_IC_ALL       0xFu
#define SPI0_STAT_BUSY    (1u << 4)
#define SPI0_CTRL0_FRESET (3u << 6)

static volatile uint8_t tx_buf[K6BT_MAX_FRAME];
static volatile uint8_t tx_len;
static volatile uint8_t tx_idx;
static volatile bool    tx_ready = true;
static uint16_t         tx_timer;

static volatile uint8_t rx_buf[K6BT_MAX_FRAME];
static volatile uint8_t rx_len;
static volatile bool    rx_pending;

volatile bool k6bt_connected = false;
uint8_t       k6bt_led_state = 0;
k6bt_stats_t  k6bt_stats;

__attribute__((weak)) void k6bt_on_notification(uint8_t group, uint8_t code) {}
__attribute__((weak)) void k6bt_frame_received(uint8_t *frame, uint8_t len) {}

OSAL_IRQ_HANDLER(SN32_SPI0_HANDLER) {
    OSAL_IRQ_PROLOGUE();
    if (SN_SPI0->RIS & SPI0_IE_RXFIFOTH) {
        if (SN_GPIO0->DATA & (1u << 1)) { // A1 high: module -> MCU
            uint8_t b = SN_SPI0->DATA;
            if (rx_len < K6BT_MAX_FRAME) rx_buf[rx_len++] = b;
            rx_pending = true;
        } else { // MCU -> module: feed the next byte
            if (tx_idx < tx_len) {
                SN_SPI0->DATA = tx_buf[tx_idx++];
            } else {
                SN_GPIO0->BCLR = (1u << 0); // A0 low
                tx_ready      = true;
                tx_idx        = 0;
            }
            (void)SN_SPI0->DATA;
        }
        SN_SPI0->IC = SPI0_IE_RXFIFOTH;
    }
    OSAL_IRQ_EPILOGUE();
}

void k6bt_init(void) {
    gpio_set_pin_output(K6BT_IRQ_PIN);
    gpio_write_pin_low(K6BT_IRQ_PIN);
    gpio_set_pin_input_high(K6BT_INT_PIN);

    SN_SYS1->AHBCLKEN |= (1u << 12); // SPI0 clock
    uint32_t c = SN_SPI0->CTRL0;
    c = (c & ~(0xFu << 8)) | (7u << 8); // DL = 8 bit
    c |= (1u << 3);                     // MS: slave
    c &= ~((1u << 1) | (1u << 2));      // no loopback, SDO enabled
    c &= ~(7u << 15);                   // RX FIFO threshold 0
    c &= ~(7u << 12);                   // TX FIFO threshold 0
    SN_SPI0->CTRL0  = c;
    SN_SPI0->CLKDIV = (SN_SPI0->CLKDIV & ~0xFFu) | 2u;
    SN_SPI0->CTRL1  = 0; // MSB first, CPOL0, CPHA0
    SN_SPI0->CTRL0 &= ~(1u << 18);       // SELDIS = 0: hardware SEL
    SN_SPI0->CTRL0 |= SPI0_CTRL0_FRESET; // FIFO/FSM reset
    SN_SPI0->IC = SPI0_IC_ALL;
    SN_SPI0->IE = SPI0_IE_RXFIFOTH;
    nvicEnableVector(SN32_SPI0_NUMBER, 0);
    SN_SPI0->CTRL0 |= 1u; // SPIEN
    tx_ready = true;
}

bool k6bt_send(const uint8_t *frame, uint8_t len) {
    if (len == 0 || len > K6BT_MAX_FRAME) return false;
    uint16_t t = timer_read();
    while (!tx_ready) {
        k6bt_task();
        if (timer_elapsed(t) > K6BT_TX_TIMEOUT_MS + 20) {
            k6bt_stats.busy_drops++;
            return false;
        }
    }
    chSysLock();
    SN_GPIO0->BSET = (1u << 0); // A0 high: request
    for (uint8_t i = 0; i < len; i++) tx_buf[i] = frame[i];
    tx_len = len;
    while (SN_SPI0->STAT & SPI0_STAT_BUSY) {}
    SN_SPI0->CTRL0 |= SPI0_CTRL0_FRESET;
    for (uint16_t w = 0; ((SN_SPI0->CTRL0 & SPI0_CTRL0_FRESET) == SPI0_CTRL0_FRESET) && w < 1000; w++) {}
    tx_idx     = 1;
    rx_len     = 0;
    rx_pending = false;
    tx_ready   = false;
    SN_SPI0->DATA = tx_buf[0];
    chSysUnlock();
    tx_timer = timer_read();
    k6bt_stats.sends++;
    return true;
}

bool k6bt_control(uint8_t group, uint8_t param) {
    uint8_t f[3] = {K6BT_CONTROL, group, param};
    return k6bt_send(f, 3);
}

static void k6bt_parse(uint8_t *f, uint8_t n) {
    k6bt_stats.rx_frames++;
    k6bt_stats.last_rx_len = n;
    for (uint8_t i = 0; i < 4; i++) k6bt_stats.last_rx[i] = i < n ? f[i] : 0;

    k6bt_frame_received(f, n);

    if (n >= 2 && f[0] == K6BT_LED_STATE) {
        k6bt_led_state = f[1] & 7;
        return;
    }
    if (n >= 3 && f[0] == K6BT_NOTIFICATION) {
        if (f[1] == K6BT_NOTIF_BT) {
            if (f[2] == K6BT_BT_CONNECTED) k6bt_connected = true;
            if (f[2] == K6BT_BT_DISCONNECTED || f[2] == K6BT_BT_PAIRING || f[2] == K6BT_BT_CONNECTING) k6bt_connected = false;
        }
        if (f[1] == K6BT_NOTIF_BATTERY && f[2] == K6BT_BATT_WAKE_MCU) {
            wait_ms(10);
            k6bt_control(K6BT_GROUP_BT, K6BT_WAKE_ACK); // stock acks this one only
        }
        k6bt_on_notification(f[1], f[2]);
        return;
    }
    k6bt_stats.rx_bad++;
}

void k6bt_task(void) {
    if (!tx_ready && timer_elapsed(tx_timer) > K6BT_TX_TIMEOUT_MS) {
        chSysLock();
        SN_GPIO0->BCLR = (1u << 0);
        tx_ready      = true;
        tx_idx        = 0;
        SN_SPI0->IE   = SPI0_IE_RXFIFOTH;
        chSysUnlock();
        k6bt_stats.timeouts++;
    } else if (!tx_ready) {
        return;
    } else if (tx_idx == 0 && tx_len) {
        tx_len = 0;
        k6bt_stats.done++;
    }
    if (rx_pending && !(SN_GPIO0->DATA & (1u << 1))) {
        uint8_t f[K6BT_MAX_FRAME], n;
        chSysLock();
        n = rx_len;
        for (uint8_t i = 0; i < n; i++) f[i] = rx_buf[i];
        rx_len     = 0;
        rx_pending = false;
        chSysUnlock();
        if (n) k6bt_parse(f, n);
    }
}

// ---- QMK custom Bluetooth driver -------------------------------------------

void bluetooth_init(void) {
    k6bt_init();
}

void bluetooth_task(void) {
    k6bt_task();
}

bool bluetooth_is_connected(void) {
    return true; // stock sends reports regardless; the module buffers/drops
}

uint8_t bluetooth_keyboard_leds(void) {
    return k6bt_led_state;
}

void bluetooth_send_keyboard(report_keyboard_t *report) {
    uint8_t f[9];
    f[0] = K6BT_REPORT_KEYBOARD;
    f[1] = report->mods;
    f[2] = 0;
    memcpy(&f[3], report->keys, 6);
    k6bt_send(f, 9);
}

void bluetooth_send_consumer(uint16_t usage) {
    uint8_t f[3] = {K6BT_REPORT_CONSUMER, (uint8_t)(usage >> 8), (uint8_t)(usage & 0xFF)};
    k6bt_send(f, 3);
}

void bluetooth_send_system(uint16_t usage) {
    uint8_t f[2] = {K6BT_REPORT_SYSTEM, (uint8_t)usage};
    k6bt_send(f, 2);
}
