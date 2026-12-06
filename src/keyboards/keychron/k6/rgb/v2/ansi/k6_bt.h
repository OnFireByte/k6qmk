// Copyright 2026 mgrenonville
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Minimal ITON Bluetooth transport (K3 v2 style), used for the Keychron K6.
// SPI0 slave, byte-per-interrupt TX, A0 = request, A1 = module busy.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define K6BT_REPORT_KEYBOARD 0xA1
#define K6BT_REPORT_CONSUMER 0xA3
#define K6BT_REPORT_SYSTEM   0xA4
#define K6BT_CONTROL         0xA6
#define K6BT_LED_STATE       0xB1
#define K6BT_NOTIFICATION    0xB6

#define K6BT_GROUP_POWER 0x25
#define K6BT_GROUP_USB   0x58
#define K6BT_GROUP_BT    0x51

#define K6BT_USB_MODE        0x01
#define K6BT_WAKE_ACK        0x60
#define K6BT_QUERY_BATTERY   0x61
#define K6BT_DISABLE_SLEEP   0x65
#define K6BT_ENABLE_SLEEP    0x68
#define K6BT_RESET_PAIRING   0x70
#define K6BT_SWITCH_PROFILE  0x81
#define K6BT_ENTER_PAIRING   0x89

#define K6BT_NOTIF_BATTERY   0x5A
#define K6BT_NOTIF_BT        0x51
#define K6BT_BATT_BELOW_30   0x01
#define K6BT_BATT_30_70      0x02
#define K6BT_BATT_ABOVE_70   0x04
#define K6BT_BATT_LOW        0x06
#define K6BT_BATT_SHUTDOWN   0x07
#define K6BT_BATT_SLEEP_REQ  0x08
#define K6BT_BATT_WAKE_MCU   0x0B
#define K6BT_BT_CONNECTED    0x76
#define K6BT_BT_PAIRING      0x77
#define K6BT_BT_DISCONNECTED 0x78
#define K6BT_BT_CONNECTING   0x79

typedef struct {
    uint16_t sends, done, timeouts, busy_drops, rx_frames, rx_bad;
    uint8_t  last_rx[4];
    uint8_t  last_rx_len;
} k6bt_stats_t;

extern volatile bool k6bt_connected;
extern uint8_t       k6bt_led_state;
extern k6bt_stats_t  k6bt_stats;

void k6bt_init(void);
void k6bt_task(void);
bool k6bt_send(const uint8_t *frame, uint8_t len);
bool k6bt_control(uint8_t group, uint8_t param);

// Board-level callbacks (weak), called from k6bt_task (thread context).
void k6bt_on_notification(uint8_t group, uint8_t code);
void k6bt_frame_received(uint8_t *frame, uint8_t len);
