# Build and operate V13

No hardware access is required to read the source or run the offline tools. Flashing replaces the connected controller's firmware. The two sketches target different chips.

## Arduino setup

Install Arduino IDE or Arduino CLI and Espressif's Arduino-ESP32 platform using the board-manager URL:

```text
https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

The original hardware-tested versions were **3.3.10 for classic ESP32 V13** and **3.3.12 for the C3 port**. The Wi-Fi-hardened publication copies are compile-checked with **3.3.12**; they have not been flashed onto the owner’s working controller. No additional third-party Arduino library is needed: WiFi, WebServer and the IDF RMT driver come with the platform.

### Configure private Wi-Fi first (both variants)

See [the Wi-Fi guide](WIFI_SECURITY.md). Beside the chosen sketch, copy `network_config.example.h` to `network_config.local.h`, set a unique 16–63-character passphrase and optionally change the SSID. The default placeholder, empty/short keys and a missing local file deliberately fail compilation. Never commit the `.local.h` file. The example contains no working password.

### ESP32-C3 SuperMini

Open `firmware/esp32c3/led_gordijn_signal_lab_v13_c3/led_gordijn_signal_lab_v13_c3.ino`.

Select ESP32C3 Dev Module, USB CDC On Boot enabled, DIO, 4 MB flash and default partition scheme. The tested board actually reported 4 MB flash; verify your own variant.

From the repository root, with CLI configured for Espressif boards:

```sh
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,FlashMode=dio,FlashSize=4M,PartitionScheme=default --output-dir build/c3 firmware/esp32c3/led_gordijn_signal_lab_v13_c3
arduino-cli upload --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,FlashMode=dio,FlashSize=4M,PartitionScheme=default --port YOUR_PORT --input-dir build/c3 firmware/esp32c3/led_gordijn_signal_lab_v13_c3
```

Replace `YOUR_PORT` with your actual port (`arduino-cli board list`), for example a Windows COM port or a Linux serial-device path. The owner's C3 used COM6. Do not assume that number on another computer. The C3 bootloader starts at 0x0; let the board uploader select offsets instead of applying classic ESP32 offsets manually.

### Classic ESP32

Open `firmware/esp32/led_gordijn_signal_lab_v13/led_gordijn_signal_lab_v13.ino` and select ESP32 Dev Module.

```sh
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build/esp32 firmware/esp32/led_gordijn_signal_lab_v13
arduino-cli upload --fqbn esp32:esp32:esp32 --port YOUR_PORT --input-dir build/esp32 firmware/esp32/led_gordijn_signal_lab_v13
```

The timing/protocol/rendering code and embedded UI remain unmodified. Only the public Wi-Fi configuration and AP initialization differ from the recorded original source. Some classic source comments predate later hardware tests; current validation is documented separately.

## First run

Verify the [wiring and supply](HARDWARE.md). The owner flashed with the curtain disconnected from the inadequate PC supply, then disconnected USB before reconnecting the curtain and the stable standalone USB-C supply.

The red pulsing heart starts after AP initialization. Connect a phone to:

| Setting | Default |
|---|---|
| SSID | `HelloFairy-Gordijn` |
| Password | Your private `WIFI_PASSWORD`; no shipped default |
| URL | `http://192.168.4.1` |
| Maximum AP clients | 2 |

Keep the Wi-Fi connection when the phone reports no internet. There is no captive portal. The interface is Dutch and uses no external web resources. Edit only your ignored `network_config.local.h` to configure credentials. A stored phone password can allow reconnection without another prompt; that does not mean the AP is open. The publication code explicitly requests and verifies WPA2-PSK. See [security details](WIFI_SECURITY.md).

Brightness is limited to 1–31; this is not a power/current limit. Step time is 100–1000 ms. At the default 200 ms per step, the ten-step heart cycle takes two seconds. If updates outrun whole contexts, steps can be coalesced rather than truncating frames. Settings are lost after reset.

“Pauze” freezes animation but continues transmitting. “Licht uit” sends black pixels; it does not disconnect supply power.

## Serial: 115200 baud

| Command | Effect |
|---|---|
| `0` | Captured original red, RGB(30,0,0) |
| `1` | Captured original blue; later cycle context not fully captured |
| `2` / `3` | One red pixel at index 0 / 399; remaining pixels blue |
| `4` | Generated exact mode-2 control image/context |
| `5` / `6` / `7` / `8` / `9` | RGB strands / circle / gradient / rainbow / heart |
| `s` / `r` | Stop at context boundary / restart selected mode |
| `c` | Stop and select original context policy |
| `f` | Stop and select full-frame-only diagnostic; generated modes require context |
| `o` | One shot of selected mode/policy |
| `p` / `?` / `h` | Status / help |
| `w` | C3-only read-only Wi-Fi/memory diagnostic |
| `+` / `-` | Adjust generated brightness |
| `a` | Restart animation clock |
| `m` | Legacy mapping toggle; confirmed physical effects ignore it |
| `g` | One intentional 100 ms gate-LOW gap inside the same transaction |
| `b` / `d` | Boundary restart diagnostics, with / without channel disable-enable |

`0`–`9` are single-character commands. Sending `20` does **not** select web effect 20; it selects 2 and then 0. Web-only effects 10–23 use the HTTP interface. A web action can replace a serial test mode: leave it untouched during controlled reference tests. A controller reset restarts the default heart, not the last selected mode.

Stop confirmation is meaningful only for the current boot. A USB powercycle starts TX again. A DC meter reading taken during TX can be an average waveform voltage.

## HTTP endpoints

| Endpoint | Behavior |
|---|---|
| `GET /` | Embedded web UI |
| `GET /api/state` | Version, selected mode, brightness, speed, pause/running/fault, pending generation, counters and heap |
| `POST /api/set` | Form fields `mode`, `brightness`, `speed`, `paused` |

Allowed generated modes are 5–23, brightness 1–31, speed 100–1000 ms and paused 0 or 1. All fields are required. Example from a client connected to the AP:

```sh
curl -X POST http://192.168.4.1/api/set -d 'mode=20&brightness=31&speed=200&paused=0'
```

Web modes 20/21/22/23 mean solid red/black/green/blue. Counters label **encoded** data and can lead physically displayed data. No OTA, persistent application configuration, filesystem or BLE controller integration is implemented.
