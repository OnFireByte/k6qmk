# Keychron K6 RGB (ANSI) — QMK + VIA with working Bluetooth

A build of [SonixQMK](https://github.com/SonixQMK/qmk_firmware) for the
**Keychron K6 RGB ANSI** (hot-swap, MCU `SN32F248B`, Bluetooth module
`CYW20730`/ITON on SPI0) where **Bluetooth actually works**: pairing, three
profiles, typing over BLE, battery query and idle sleep.

Verified on hardware (December 2026): USB typing, BLE pairing, typing over BLE,
profile switching, battery query, idle sleep and wake.

> This is **not** for the white-backlight K6, the K6 Pro, or any ISO variant —
> those use different hardware or layouts.

## Download

Grab the firmware from
**[Releases](https://github.com/OnFireByte/k6qmk/releases/latest)** — direct
download:
[`keychron_k6_rgb_v2_ansi_via_bt.bin`](https://github.com/OnFireByte/k6qmk/releases/latest/download/keychron_k6_rgb_v2_ansi_via_bt.bin).

| Asset | |
| --- | --- |
| `keychron_k6_rgb_v2_ansi_via_bt.bin` | **Flash this** (VIA + Bluetooth) |
| `keychron_k6_rgb_v2_ansi_via_bt.hex` | Same image, Intel HEX |
| `keychron_k6_ansi_via.json` | VIA definition (load as a draft) |

SHA-256 of the binary:

```
69f2b34bd726d0178887e6b28e8b1e174ed5ed2e87035033d5e1851d22ebdfb5
```

## Flashing

This is a SonixQMK firmware, so the first flash needs the **boot pads** on the
PCB: the stock firmware has no bootloader key. Disassembly and the exact pad
location are covered in the
[QMK-on-K6 guide](https://github.com/CanUnesi/QMK-on-K6) (sections 1, 5 and 6).

1. **Download the stock Keychron K6 Bluetooth firmware first**, so you can roll
   back: <https://www.keychron.com/pages/bluetooth-firmware-for-k6-windows-version-ansi-us-layout-1>
2. Unplug USB, disconnect the battery, put the side switch on **Cable**.
3. Disassemble to the PCB (side plates, plate screws — see the guide).
4. Short the two `BOOT` pads with tweezers **while** plugging the USB cable in.
5. Open [Sonix Flasher](https://github.com/SonixQMK/sonix-flasher/releases/latest)
   (`flasher-win.zip`):
   - device type: **`SN32F24x`**
   - qmk offset: **`0x00`**
   - press **Refresh** → `SN32F248B (bootloader) [0C45:7040]`
6. Click **Flash QMK…** and choose `keychron_k6_rgb_v2_ansi_via_bt.bin`.
   Flashing starts as soon as the file is selected — don't unplug.
7. Reconnect the battery, replug USB, and check that USB typing works.

Later flashes do not need the pads: **Fn2 + Backspace** is `QK_BOOT`.

The SN32 bootloader lives in ROM, so the board stays recoverable: repeat the
pad procedure and flash the stock image.

## Bluetooth

The module is powered by the battery. Keep the battery connected, and the side
switch on **Bluetooth**.

> **Unplug USB to type over Bluetooth.** The firmware prefers USB whenever a
> cable is present (`CONNECTION_HOST_AUTO`); with the cable out, all reports go
> to the Bluetooth link.

1. Hold **Fn1** and tap **Q / W / E** to select profile 1 / 2 / 3.
2. Hold **Fn2** and tap **P** to pair. The active profile key blinks **blue**.
3. Pair from the host (phone, tablet, another PC) — the module advertises with
   its stored name.
4. Hold **Fn2** and tap **B** for the battery gauge (bar of LEDs).
5. **Fn2 + Tab** resets the pairing.

LED feedback on the active profile key (Q/W/E):

| Colour | Meaning |
| --- | --- |
| Blue, fast blink | Pairing / advertising |
| Yellow, blink | Connecting |
| Green, 1.5 s | Connected |
| Red, 1.5 s | Disconnected |

Fn1/Fn2 are the two keys between Space and the arrow cluster.

### Idle sleep

Timings follow the stock firmware:

- **40 s** without input while not connected
- **10 min** without input while connected
- paused while pairing
- the module's own sleep request is honoured
- any key wakes the keyboard
- no sleep while USB is plugged

"Sleep" turns the LEDs off (the dominant draw) while the matrix keeps scanning,
same as the K3 v2 port. It is not MCU deep sleep.

## VIA

The keyboard is not in VIA's official definition database and must be
sideloaded (VID/PID `0x3434/0xFE0A`). The firmware reports VIA protocol 13, so
VIA requires a **V3** definition; `keychron_k6_ansi_via.json` is one.

1. Open <https://usevia.app> in Chrome/Edge and authorize the keyboard.
2. **Settings** → enable **Show Design tab** → confirm (reload if needed).
3. **Design** tab → confirm the warning → leave **Use V2 definitions** off.
4. **Load Draft Definition** → **Load** → `keychron_k6_ansi_via.json`.

## Key map summary

| Combo | Action |
| --- | --- |
| Fn1 + Q / W / E | Bluetooth profile 1 / 2 / 3 |
| Fn2 + P | Pair |
| Fn2 + Tab | Reset pairing |
| Fn2 + B | Battery gauge |
| Fn2 + Backspace | Bootloader |
| Top-right light key | Next RGB effect (Fn1 + light: RGB on/off) |

## Build from source

The full keyboard source lives in [`src/`](src) and is the exact code that
produced the release binary.

```
src/keyboards/keychron/k6/rgb/v2/...   keyboard definition, RGB, DIP switches
  ansi/k6_bt.c, ansi/k6_bt.h           Bluetooth transport (custom driver)
  ansi/ansi.c                          key handling, indicators, sleep
  ansi/rules.mk                        BLUETOOTH_DRIVER=custom, LTO, RGB sleep
  ansi/keyboard.json                   data-driven definition (VIA layout, RGB)
  via_json/k6_ansi.json                VIA definition
scripts/build.sh                       clone + patch + build
```

Requirements: Linux or WSL, `git`, Python 3, and the xPack
`arm-none-eabi-gcc` 10.3.1 toolchain (the version SonixQMK pins).
Set `ARM_TOOLCHAIN` if it is not on `PATH`.

```bash
./scripts/build.sh          # clones SonixQMK into ~/k6-qmk-build, builds, copies artifacts
```

`build.sh` checks out SonixQMK `sn32_develop` at
`c9f3803ff1cb910a713c6202cab357268cf98fa6`, replaces the `keychron/k6` tree with
`src/`, and runs:

```bash
make keychron/k6/rgb/v2/ansi:via
```

## Why this fork has a custom Bluetooth driver

`iton_bt` pre-stages a full frame into the SN32 SPI slave TX FIFO before the
module clocks it. On this module that "completes" but the module ignores every
command — pairing and battery queries silently do nothing. The K4 v2 needed
ChibiOS-Contrib SPI-slave fixes (SonixQMK/ChibiOS-Contrib#72); that patch halted
this board at boot.

So `k6_bt.c` implements the stock transport directly, as reverse engineered for
the K3 v2 (PR #501): SPI0 slave, only byte 0 preloaded, one TX byte fed per SPI
interrupt as the module clocks, A0 raised per request and dropped after the last
byte, frames parsed when A1 drops, only the wake notification acknowledged.
The result was immediate: `A6 51 89` is answered with `B6 51 77` and the module
advertises.

## Home-row mods (branch)

The `home-row-mods` branch adds urob-style timeless home-row mods and a small
set of combos on top of the release firmware. See
[docs/home-row-mods.md](docs/home-row-mods.md) for the ZMK-to-QMK mapping, the
home-row layout, the combo table and the tuning knobs.

## Credits

This firmware exists because of these people's work:

- **[mintyleaf](https://github.com/mintyleaf)** — created the Keychron K6 port
  ([PR #390](https://github.com/SonixQMK/qmk_firmware/pull/390)) and later got
  Bluetooth working on it in the
  [`mintyleaf_k6`](https://github.com/mintyleaf/qmk_firmware/tree/mintyleaf_k6)
  branch; `ansi.c` and the keymaps derive from that work.
- **[mgrenonville](https://github.com/mgrenonville)** — reverse engineered the
  stock K3 v2 firmware and built the stock-style ITON transport
  ([PR #501](https://github.com/SonixQMK/qmk_firmware/pull/501)); `k6_bt.c` is
  adapted from it, and that transport is what made the module respond on this
  board after every command had been silently ignored.
- **[1Conan](https://github.com/1Conan)** — wrote the original ITON Bluetooth
  driver and mapped the SPI protocol
  ([PR #292](https://github.com/SonixQMK/qmk_firmware/pull/292)).
- **[reubenjs](https://github.com/reubenjs)** — reworked that driver and
  identified the SN32 SPI-slave behaviour that made the module ignore commands
  ([PR #485](https://github.com/SonixQMK/qmk_firmware/pull/485),
  [ChibiOS-Contrib#72](https://github.com/SonixQMK/ChibiOS-Contrib/pull/72)).
- **[CanUnesi](https://github.com/CanUnesi)** — wrote the
  [QMK-on-K6 guide](https://github.com/CanUnesi/QMK-on-K6) with the
  disassembly and boot-pad procedure used for flashing.
- **dexter93, KeijoMika, Adam Honse, Stephen Peery** — the earlier
  Keychron/Redragon/Kemove ports this K6 port is built on.

Each source file keeps its original copyright header and SPDX identifier.

## License

GPL-2.0-or-later, matching QMK. See [LICENSE](LICENSE). Individual files retain
their original copyright headers and SPDX identifiers.
