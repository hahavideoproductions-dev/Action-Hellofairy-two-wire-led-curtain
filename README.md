# Hello Fairy two-wire RGB LED curtain

Measured protocol notes, raw logic-analyzer captures and working ESP32 firmware for one **400-pixel, 20 × 20 Hello Fairy curtain**. Power and pixel commands share the same two wires. A low-side N-channel MOSFET modulates the return conductor.

This project implements a working driver without a manufacturer datasheet. The classic ESP32 V13 implementation and an independently validated **ESP32-C3 SuperMini port** are included. Publication copies have Wi-Fi-only security hardening; timing, RGB, animations and the web UI are preserved. The exact pixel IC and official protocol name remain unknown. Compatibility with other Hello Fairy products is untested.

## What works

- Individual RGB control and the observed physical matrix mapping.
- Full 400-pixel frames, preserving the original shorter context blocks.
- Hearts, circles, rainbow, moving effects and solid colors.
- A self-contained local Wi-Fi web interface; no internet or original controller required.
- ESP32 GPIO18 and ESP32-C3 GPIO5, using continuous RMT streaming.

The C3 version passed the owner's final color, effect and web-control tests on a stable 5 V USB-C supply. Short raw gate captures also passed the timing checks, including captures during phone operation. This is **not** a calibrated analog characterization or a long-duration reliability guarantee. See [validation](docs/VALIDATION.md).

## Start here

| Topic | Document |
|---|---|
| Measured encoding, frame structure and unknown fields | [Protocol](docs/PROTOCOL.md) |
| MOSFET wiring, polarity and the power-sag failure | [Hardware and power](docs/HARDWARE.md) |
| Build, flash, Wi-Fi, serial and HTTP control | [Firmware](docs/FIRMWARE.md) |
| C3 memory limits and unchanged timing | [ESP32-C3 port](docs/ESP32_C3.md) |
| What was actually measured or visually confirmed | [Validation and evidence](docs/VALIDATION.md) |
| Analyze the supplied captures yourself | [Reproducing the research](docs/REPRODUCING.md) |
| Unidentified chips and related research | [Open questions and sources](docs/OPEN_QUESTIONS.md) |
| Earlier mistakes and implementation lessons | [Research history](docs/HISTORY.md) |

## Quick start: ESP32-C3

1. Use a stable supply that remains approximately **5 V at the curtain under load**. The owner's previous PC USB path fell to 4.28–4.32 V and produced wrong colors, flashing and an unusable drain waveform. A different USB-C supply held 5 V and restored correct operation. Those values describe this setup, not a universal device voltage specification.
2. Wire the [low-side MOSFET circuit](docs/HARDWARE.md). Do not connect an ESP32 GPIO directly to L1−.
3. Copy `network_config.example.h` to `network_config.local.h` beside the sketch and replace the rejected placeholder with your own unique 16–63-character passphrase. The private file is ignored by Git. Then build the [C3 sketch](firmware/esp32c3/led_gordijn_signal_lab_v13_c3) with Arduino-ESP32 **3.3.12**, ESP32C3 Dev Module, USB CDC enabled, DIO and 4 MB flash. Full commands are in [firmware instructions](docs/FIRMWARE.md).
4. After startup, connect to the SSID and private passphrase you configured, then open `http://192.168.4.1`. WPA2-PSK is requested explicitly and verified before HTTP starts. No universal password or open-network fallback is shipped.
5. The pulsing red heart starts automatically. The existing interface is in Dutch. Settings are volatile.

## Repository layout

```text
firmware/esp32/       classic ESP32 V13; Wi-Fi-only publication hardening
firmware/esp32c3/     validated GPIO5 C3 source
captures/original/   nine original .sr captures, unchanged
captures/validation/ selected raw validation/failure captures and measurement index
evidence/            recorded analyses, mapping observations and provenance
tools/               offline decoding, timing audit and verification
docs/                current English documentation and dated Dutch lab reports
```

The repository contains source rather than bundled Arduino/ESP-IDF binaries. Compilation regenerates the firmware. The final C3 application used in the hardware test is identified by SHA256 in [release evidence](evidence/final-c3-status.json).

## Reproduce the basic findings

```sh
python -m pip install -r requirements.txt
python tools/verify_dataset.py
python tools/verify_firmware.py
python tools/verify_manifest.py
```

The original dataset contains **115 complete 400-pixel blocks**. Its 114 shorter bounded blocks in the recordings with complete frames match the corresponding full-frame prefixes. The scripts operate offline and never open a serial port or modify hardware.

## Status and scope

Measured on this device: variable-length short/long pulse pairs; `00 01` preceding RGB data; MSB-first bytes; 400-pixel blocks; repeat/prefix context; confirmed matrix orientation. Unknown: the meaning of `00 01`, complete startup/address programming, formal timing tolerances, full brightness range, pixel IC and manufacturer protocol name. The software limit of 31 per channel is a tested application limit, **not proof of a five-bit protocol**.

Public-source comparisons are dated research notes, not a claim that nobody has documented this protocol elsewhere. This is an independent project, unaffiliated with Hello Fairy or any candidate chip manufacturer. Research combined hands-on measurements and owner observations with AI-assisted analysis and firmware development.

## Publication security

Read [Wi-Fi setup and security](docs/WIFI_SECURITY.md) and the [publication audit](docs/PUBLICATION_AUDIT.md). The original report of an open AP was resolved: the phone had remembered its password. The owner’s running firmware was not changed. Public source now requires private configuration; the Wi-Fi-only changes are compile-tested, not flashed/hardware-retested. The web API is local HTTP without separate user authentication; any authorized AP client can control the curtain.

## License

Project-authored code, documentation and contributed measurement data are provided under the [MIT License](LICENSE). External publications and manufacturer documentation retain their own rights; they are linked, not relicensed. See [provenance and publication notes](docs/PROVENANCE.md).

## Community Projects

### WLED Integration — by devBioS

[WLED Hello Fairy 2-wire](https://github.com/devBioS/WLED-hellofairy)

Community-developed WLED 16.0.1 fork that adds native support for the Action Hello Fairy 400-pixel LED curtain.

The implementation is based on the reverse-engineered protocol, signal captures, and ESP32 reference firmware from this project.

**Features:**
- Native Hello Fairy 2-wire LED output
- 20×20 RGB matrix support
- WLED effects, presets, and playlists
- Art-Net, sACN, and DDP integration
- Tested on ESP32-WROOM-32

Many thanks to [devBioS](https://github.com/devBioS) for bringing Hello Fairy support to WLED!
