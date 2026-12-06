# Keychron K6 RGB ANSI

*A 65% keyboard sold by Keychron.*

- Hardware: SN32F248BF + CYW20730 (ITON) Bluetooth module
- Maintainer of this fork: see the repository root
- Keyboard port by [mintyleaf](https://github.com/mintyleaf) (SonixQMK PR #390)
- Bluetooth transport adapted from the K3 v2 work by
  [mgrenonville](https://github.com/mgrenonville) (SonixQMK PR #501)
- Original port lineage: Redragon K566 by Adam Honse, Kemove DK63 by Stephen
  Peery, Keychron K4 by Dimitris Mantzouranis, Keychron K2 by KeijoMika

Build (from a SonixQMK `sn32_develop` checkout, with this tree copied over
`keyboards/keychron/k6`):

    make keychron/k6/rgb/v2/ansi:via

or use `scripts/build.sh` from the repository root, which does the checkout,
copy and build in one step. Flashing and Bluetooth pairing are documented in
the repository README.

* * *
