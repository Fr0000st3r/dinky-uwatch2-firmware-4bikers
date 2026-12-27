# Dinky — UWATCH2 Firmware 4 Bikers

Custom firmware for the **Umidigi UWATCH2**, turning it into a BLE motorcycle
navigation display: a giant turn arrow, distance and street name sent from an
Android companion app reading Google Maps indications.

Named after **Dinky**, my dog, who supervised development from my legs.

> ⚠️ **Warning:** flashing custom firmware is irreversible on this watch —
> there is no way back to the stock firmware, and a bad flash can brick it.
> This is a personal hobby project, tested only on my own UWATCH2
> (MOY-TCV3-2.0.0). Flash at your own risk.

## Based on ATCwatch

This project is a derivative work of
**[ATCwatch](https://github.com/atc1441/ATCwatch)** by
**Aaron Christophel ([@atc1441](https://github.com/atc1441))**, custom
Arduino C++ firmware for the P8, PineTime and many DaFit smartwatches.
The bootloader, BLE stack integration, menu system, drivers and most of the
firmware come from his work — without ATCwatch, this project would not exist.

This is an unofficial fork/derivative and is not affiliated with or endorsed
by Aaron Christophel, Umidigi or DaFit.

Upstream credits also go to Daniel Thompson
([wasp-os](https://github.com/daniel-thompson/wasp-os)) and
[@endian-albin](https://github.com/endian-albin) for licensing help, as noted
in the original ATCwatch README.

## What I changed

- **MotoNav screen** (`menu_MotoNav.h`): full-screen navigation view with a
  giant 144×96 bitmap turn arrow (left / right / straight), distance and
  street name, readable at a glance on the motorcycle.
- **BLE navigation command** (`AT+NAV=<L|R|other>|<distance>|<street>`,
  parsed in `ble.cpp`): lets the companion app push each Maps indication to
  the watch over service `0x190A`, characteristic `0x0001`.
- **Wake on navigation**: every `AT+NAV` update wakes the watch, jumps to the
  MotoNav screen and resets a 10-minute sleep timer, so the indication stays
  visible while riding.
- Tuned and tested on the Umidigi UWATCH2 (P8 variant pinout).

## Companion app

The Android companion that reads Google Maps notifications and sends them to
the watch lives in a separate repo:
**[Fr0000st3r/moto-nav](https://github.com/Fr0000st3r/moto-nav)**

## Building

1. Use the portable D6 Arduino IDE linked from the
   [ATCwatch README](https://github.com/atc1441/ATCwatch) (Windows).
2. Open `ATCwatch/ATCwatch.ino`.
3. Select the **DaFit Watch Bootloader 23** board and compile; Arduino
   generates the DFU update zip you flash to the watch.

## License

This program is based on ATCwatch, created by Aaron Christophel and made
available under the **GNU General Public License version 3 or, at your
option, any later version** (`GPL-3.0-or-later`). My modifications are
distributed under the same license. See the [`LICENSES/`](LICENSES/)
directory for the full texts.

- Icons: Apache License 2.0, from
  [Remix Icon](https://github.com/Remix-Design/RemixIcon) and
  [Material Design Icons](https://github.com/google/material-design-icons/)
  (boot logo).
- Montserrat font: SIL Open Font License 1.1, from
  [Google Fonts](https://fonts.google.com/specimen/Montserrat).

Original copyright notices and SPDX headers in the source files are kept
intact, as required by their licenses.
