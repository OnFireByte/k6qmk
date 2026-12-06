/*
Copyright 2024 mintyleaf

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.
*/

#include "quantum.h"
#include "keymap.h"
#include "usb_util.h"
#include "k6_bt.h"

bool bluetooth_dip_switch = false;
static uint8_t  bt_profile = 0;

// Idle sleep in BT mode: stock timings, LEDs off, any key wakes.
#define IDLE_CONNECTED_MS    (10UL * 60UL * 1000UL)
#define IDLE_DISCONNECTED_MS (40UL * 1000UL)
#define PAIRING_MAX_MS       (120UL * 1000UL)

static bool     sleeping      = false;
static bool     sleep_request = false;
static bool     pairing       = false;
static uint32_t pairing_time  = 0;

#define BT_EVENT_CONNECTED    1
#define BT_EVENT_DISCONNECTED 2
#define BT_EVENT_PAIRING      3
#define BT_EVENT_CONNECTING   4

static uint8_t  bt_event      = 0;
static uint16_t bt_event_time = 0;

static uint8_t  battery_level = 0;
static uint16_t battery_time  = 0;

void k6bt_on_notification(uint8_t group, uint8_t code) {
    if (group == K6BT_NOTIF_BT) {
        switch (code) {
            case K6BT_BT_CONNECTED:
                bt_event = BT_EVENT_CONNECTED;
                pairing  = false;
                break;
            case K6BT_BT_DISCONNECTED:
                bt_event = BT_EVENT_DISCONNECTED;
                pairing  = false;
                break;
            case K6BT_BT_PAIRING:
                bt_event     = BT_EVENT_PAIRING;
                pairing      = true;
                pairing_time = timer_read32();
                break;
            case K6BT_BT_CONNECTING:
                bt_event = BT_EVENT_CONNECTING;
                break;
            default:
                return;
        }
        bt_event_time = timer_read();
        return;
    }

    if (group == K6BT_NOTIF_BATTERY) {
        switch (code) {
            case K6BT_BATT_ABOVE_70:
                battery_level = 4;
                break;
            case K6BT_BATT_30_70:
                battery_level = 3;
                break;
            case K6BT_BATT_BELOW_30:
                battery_level = 2;
                break;
            case K6BT_BATT_LOW:
                battery_level = 1;
                break;
            case K6BT_BATT_SLEEP_REQ:
                sleep_request = true;
                return;
            default:
                return;
        }
        battery_time = timer_read();
    }
}

static void sleep_enter(void) {
    sleeping      = true;
    sleep_request = false;
    rgb_matrix_set_suspend_state(true);
}

static void sleep_exit(void) {
    sleeping = false;
    rgb_matrix_set_suspend_state(false);
}

void housekeeping_task_user(void) {
#ifdef BLUETOOTH_ENABLE
    if (!bluetooth_dip_switch || usb_connected_state()) {
        if (sleeping) {
            sleep_exit();
        }
        return;
    }
    if (sleeping) {
        if (last_input_activity_elapsed() < 50) {
            sleep_exit();
        }
        return;
    }
    if (pairing) {
        if (timer_elapsed32(pairing_time) < PAIRING_MAX_MS) {
            return;
        }
        pairing = false;
    }
    uint32_t limit = k6bt_connected ? IDLE_CONNECTED_MS : IDLE_DISCONNECTED_MS;
    if (sleep_request || last_input_activity_elapsed() > limit) {
        sleep_enter();
    }
#endif
}

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
#ifdef BLUETOOTH_ENABLE
    if (bluetooth_dip_switch && record->event.pressed) {
        switch (keycode) {
            case BT_PROFILE1:
            case BT_PROFILE2:
            case BT_PROFILE3: {
                uint8_t idx = keycode - BT_PROFILE1;
                k6bt_control(K6BT_GROUP_BT, K6BT_SWITCH_PROFILE + idx);
                bt_profile = idx;
                return false;
            }
            case BT_PAIR:
                // stock sends enter_pairing three times
                for (uint8_t i = 0; i < 3; i++) {
                    k6bt_control(K6BT_GROUP_BT, K6BT_ENTER_PAIRING);
                }
                return false;
            case BT_RESET:
                k6bt_control(K6BT_GROUP_BT, K6BT_RESET_PAIRING);
                return false;
            case BT_BATTERY:
                battery_time = timer_read();
                k6bt_control(K6BT_GROUP_BT, K6BT_QUERY_BATTERY);
                return false;
            default:
                break;
        }
    }
#endif
    return process_record_user(keycode, record);
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer = get_highest_layer(layer_state);
    if (layer != WIN_BASE && layer != MAC_BASE) {
        for (uint8_t row = 0; row < MATRIX_ROWS; ++row) {
            for (uint8_t col = 0; col < MATRIX_COLS; ++col) {
                uint8_t index = g_led_config.matrix_co[row][col];
                if (index >= led_min && index < led_max && index != NO_LED && keymap_key_to_keycode(layer, (keypos_t){col, row}) > KC_TRNS) {
                    rgb_matrix_set_color(index, RGB_WHITE);
                }
            }
        }
    }

#ifdef BLUETOOTH_ENABLE
    if (!bluetooth_dip_switch) {
        return false;
    }

    uint8_t idx = 16 + bt_profile;
    if (bt_event && timer_elapsed(bt_event_time) < 1500 && idx >= led_min && idx < led_max) {
        if (bt_event == BT_EVENT_CONNECTED) {
            rgb_matrix_set_color(idx, RGB_GREEN);
        } else if (bt_event == BT_EVENT_DISCONNECTED) {
            rgb_matrix_set_color(idx, RGB_RED);
        } else if (bt_event == BT_EVENT_PAIRING) {
            if ((timer_read() / 62) % 2 == 0) {
                rgb_matrix_set_color(idx, RGB_BLUE);
            }
        } else if ((timer_read() / 125) % 2 == 0) {
            rgb_matrix_set_color(idx, RGB_YELLOW);
        }
    }

    if (battery_time && timer_elapsed(battery_time) < 1500 && battery_level) {
        int total_leds       = RGB_MATRIX_LED_COUNT;
        int leds_per_section = total_leds / 4;
        int leds_to_light_up = leds_per_section * battery_level;

        for (int i = 0; i < leds_to_light_up; i++) {
            if (i < led_min || i >= led_max) {
                continue;
            }
            if (battery_level == 4) {
                rgb_matrix_set_color(i, RGB_GREEN);
            } else if (battery_level == 3) {
                rgb_matrix_set_color(i, RGB_YELLOW);
            } else if (battery_level == 2) {
                rgb_matrix_set_color(i, RGB_ORANGE);
            } else {
                rgb_matrix_set_color(i, RGB_RED);
            }
        }
    }
#endif
    return false;
}

bool dip_switch_update_user(uint8_t index, bool active) {
    switch (index) {
        case 1:
            layer_move(active ? MAC_BASE : WIN_BASE);
            break;
#ifdef BLUETOOTH_ENABLE
        case 0:
            bluetooth_dip_switch = !active; // switch inactive in BT state
            break;
#endif
    }
    return true;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case KC_MISSION_CONTROL:
            if (record->event.pressed) {
                host_consumer_send(0x29F);
            } else {
                host_consumer_send(0);
            }
            return false;
        case KC_LAUNCHPAD:
            if (record->event.pressed) {
                host_consumer_send(0x2A0);
            } else {
                host_consumer_send(0);
            }
            return false;
        default:
            return true;
    }
}
