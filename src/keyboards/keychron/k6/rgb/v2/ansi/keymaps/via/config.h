/* Copyright 2026 OnFireByte
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

/* QMK's equivalent of ZMK's "timeless homerow mods":
 *
 * - CHORDAL_HOLD only lets a mod-tap become a hold when the other key is on
 *   the opposite hand (bilateral combinations).
 * - PERMISSIVE_HOLD settles that hold when the other key is released, which
 *   keeps rolls such as tap-F then 6 from turning into Shift+6.
 * - FLOW_TAP_TERM is ZMK's require-prior-idle-ms: an HRM pressed within
 *   150 ms of the previous key resolves immediately as a tap.
 */
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define FLOW_TAP_TERM 150

/* urob's values. The long tapping term is only a fallback now that Chordal
 * Hold and Flow Tap make the common cases timer-less. */
#define TAPPING_TERM 280
#define QUICK_TAP_TERM 175

/* Combos (see keymap.c). COMBO_QUICK_TAP_MS is the port of ZMK's
 * global-quick-tap-ms: a chord whose first key follows another key press
 * within this window types as normal taps instead. */
#define COMBO_SHOULD_TRIGGER
#define COMBO_TERM 30
#define COMBO_QUICK_TAP_MS 75

/* Let VIA's "EEPROM Reset" button (Settings/Debug -> Connected Device
 * Debugging) reset the dynamic keymap back to the compiled defaults. Without
 * this the VIA command is ignored and the old keymap survives a reflash. */
#define VIA_EEPROM_ALLOW_RESET
