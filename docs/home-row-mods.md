# Home-row mods and combos (`home-row-mods` branch)

This branch ports the ideas from
[urob's timeless homerow mods](https://www.reddit.com/r/ErgoMechKeyboards/comments/11gejh3/lpt_try_urobs_zmk_timeless_homerow_mods_combos/)
to this QMK/SonixQMK firmware. The ZMK-only features are replaced with QMK's
native equivalents, so nothing extra has to be patched into the QMK tree.

## What was ported

| ZMK / urob setting               | QMK equivalent here                        |
| -------------------------------- | ------------------------------------------ |
| `hold-trigger-key-positions`     | `CHORDAL_HOLD` + `chordal_hold_layout`     |
| `flavor = "balanced"`            | `PERMISSIVE_HOLD`                          |
| `hold-trigger-on-release`        | `PERMISSIVE_HOLD` (hold settles on release)|
| `require-prior-idle-ms = <150>`  | `FLOW_TAP_TERM 150`                        |
| `tapping-term-ms = <280>`        | `TAPPING_TERM 280`                         |
| `quick-tap-ms = <175>`           | `QUICK_TAP_TERM 175`                       |
| `global-quick-tap-ms` for combos | `combo_should_trigger()` in `keymap.c`     |

The configuration values live in
[`keymaps/via/config.h`](../src/keyboards/keychron/k6/rgb/v2/ansi/keymaps/via/config.h);
the hand layout, combos and combo gate live in
[`keymaps/via/keymap.c`](../src/keyboards/keychron/k6/rgb/v2/ansi/keymaps/via/keymap.c).

## Home-row modifiers

GACS from the pinky inwards, mirrored on the right hand:

| Left | Modifier | Right | Modifier |
| ---- | -------- | ----- | -------- |
| A    | GUI      | J     | Shift    |
| S    | Alt      | K     | Ctrl     |
| D    | Ctrl     | L     | Alt      |
| F    | Shift    | ;     | GUI      |

The real Shift keys are kept. Both `WIN_BASE` and `MAC_BASE` use the same
home-row mods.

### How the "timeless" part works

- Mod-taps no longer depend on holding the key for a fixed time.
- Chordal Hold resolves **same-hand** chords as taps, so ordinary rolls do not
  fire modifiers.
- **Opposite-hand** chords settle as a hold when the other key is released
  (`PERMISSIVE_HOLD`), so keyboard shortcuts work immediately.
- Flow Tap resolves an HRM as a tap when it is pressed within 150 ms of the
  previous key, removing the typing delay in fast prose.
- The 280 ms tapping term is only the fallback for the rare press-and-hold.

Because Shift is the one modifier that conflicts with Flow Tap during fast
capitalisation, keep using the dedicated Shift keys.

## Combos

Five bottom-row chords are defined, chosen because the bigrams are rare and
because they stay away from the home-row mods:

| Chord | Output |
| ----- | ------ |
| Z + X | Escape |
| X + C | Tab |
| C + V | Enter |
| B + N | Backspace |
| M + , | Delete |

They are examples: edit the `combo_*` arrays and `key_combos[]` table in
`keymap.c` to taste. Both keys must be pressed within `COMBO_TERM` (30 ms),
which is deliberately tight.

### Global quick tap for combos

ZMK's `global-quick-tap-ms` has no QMK setting, so `combo_should_trigger()`
implements it: if any key was pressed within `COMBO_QUICK_TAP_MS` (75 ms) before
the first key of a chord, the chord is rejected and its keys register as normal
taps. This is what keeps fast typing from turning a "zx" roll into Escape.

The gate only applies to the first key of a chord (`combo->state == 0`). Once a
chord is underway, the rest of its keys are accepted normally.

## Tuning

All values are at the top of the keymap's `config.h`:

| Define | Default | Increase it if... | Decrease it if... |
| ------ | ------- | ------------------ | ----------------- |
| `FLOW_TAP_TERM` | 150 | taps feel delayed in fast typing | a mod you wanted was typed as a letter |
| `TAPPING_TERM` | 280 | same-hand chords fire mods accidentally | a held mod takes too long to activate |
| `QUICK_TAP_TERM` | 175 | tap-then-hold becomes a mod instead of repeating | you want a mod after tapping the key once |
| `COMBO_TERM` | 30 | it is hard to press both combo keys | combos fire while typing |
| `COMBO_QUICK_TAP_MS` | 75 | combos still fire while typing | deliberate combos need an obvious pause |

As a rule of thumb, `FLOW_TAP_TERM` should be at least `10500 / WPM`; 150 ms
suits roughly 70 WPM.

## VIA

The keymap is still the VIA keymap, so VIA keeps working. Two things to know:

- VIA's dynamic keymap lives in EEPROM. If the keyboard already has a VIA
  keymap saved, flashing this firmware does not replace it. Reset the dynamic
  keymap (see below) to get the new defaults.
- Combos and the Chordal Hold geometry are compiled in; VIA cannot edit them.

The build defines `VIA_EEPROM_ALLOW_RESET`, so the reset button works:

1. Open VIA with the keyboard on USB.
2. Go to the Settings/Debug tab and find **Connected Device Debugging**.
3. Click **EEPROM Reset** → **Reset**.

That restores the compiled keymap onto the dynamic layers and clears the
macros. Without that build option the same button is silently ignored.

If you are running an older build, or just want a reset without rebuilding,
assign the QMK `EE_CLR` keycode to a spare key and press it:

1. In VIA, select a key you can live without for one press.
2. Choose **Any** from the keycode picker and enter `0x7c03` (`EE_CLR`).
3. Press the physical key. QMK clears the EEPROM and restarts; the compiled
   defaults come back.

The VIA definition (`firmware/keychron_k6_ansi_via.json`) is unchanged.

## Build

Same as the main build:

```bash
./scripts/build.sh
```

or, in an existing SonixQMK checkout:

```bash
make keychron/k6/rgb/v2/ansi:via
```
