# ESP32-C3 port

The classic V13 implementation is under `firmware/esp32`; the C3 port is separate under `firmware/esp32c3`. Both public copies received the documented Wi-Fi-only hardening. Original/private working files remain untouched; all timing/protocol/rendering code is preserved.

## Changes in the released C3 source

- Target guard selects ESP32-C3 rather than classic ESP32.
- GPIO18 becomes GPIO5.
- RMT memory changes from 256 symbols to 96: both available C3 TX blocks of 48.
- Arduino-ESP32 3.3.12 is the tested build, with SDK configuration guards for the IRAM encoder/handler and internal RMT objects.
- Boot/status text identifies the C3/GPIO5 version.
- Read-only serial command `w` reports Wi-Fi state and memory.
- AP transmit power is set to `WIFI_POWER_8_5dBm`, which made the tested board's previously invisible AP discoverable. This is a successful setting on this board, not a proven general RF explanation.

Capture arrays, timing conversion, RGB encoder, pattern code, matrix mapping, compile-time checks and web-page headers are identical between the two published firmware variants. The shared public network wrapper now requires an ignored private configuration and a verified WPA2 AP; see [Wi-Fi security](WIFI_SECURITY.md). The streaming encoder and frame handoff logic are unchanged.

## Continuous streaming, not one transaction per frame

The existing V13 simple callback encoder already streams indefinitely in one RMT transaction. It refills the finite hardware memory and changes images only at complete context boundaries. The main task writes the free internal-RAM buffer; the encoder consumes an immutable active/pending buffer. Both the full image and prefix belong to the same generation.

Normal refills add no software pause, EOF or modulo-three reset. An explicit stop or certain serial mode changes intentionally stop/restart; generated web effect changes can keep TX alive. Encoded counters describe data prepared ahead of hardware, not physically completed frames.

## C3 constraints

The C3 has two usable TX blocks of 48 symbols and no RMT DMA. This implementation claims both for one output, leaving no second TX channel. Half-buffer refills cover 48 RMT symbols, versus 128 on the classic configuration. Protocol bits and RMT packing boundaries are separate concepts: one RMT symbol holds two gate-level runs.

The original replay cases have shortest 48-symbol windows of approximately 276–291 µs. A conservative bound derived from possible generated run minima is 240 µs. These are refill budgets, not measured worst-case ISR latency.

The C3 is single-core, up to 160 MHz. Wi-Fi and RMT share that CPU. Interrupt priority is 3; ISR code and sample buffers are in internal memory. In the tested prebuilt SDK, `CONFIG_RMT_TX_ISR_CACHE_SAFE` is **off**, even though encoder/handler code is placed in IRAM. Do not claim full cache safety or enable flash writes/OTA during streaming on that basis.

The application initializes Wi-Fi before starting RMT and performs no application flash writes during replay. C3 tests used both raw captures under phone activity and visual confirmation. No implementation can be declared underrun-free under every future workload from these short tests alone.

## Build identity

- Arduino-ESP32: 3.3.12.
- Board: ESP32C3 Dev Module; DIO; 4 MB; native USB CDC enabled.
- RMT: APB source, 40 MHz resolution, 96 symbols, no DMA.
- Final application size: 1,253,963 bytes; static globals: 39,288 bytes. Two replay buffers are allocated dynamically in addition to this.
- Final tested app SHA256: `50219bdf64620b16aa6f5d130353b94f62aa243b60e6033a0d560d97f106f332`.

The original hardware-validated build, before the Wi-Fi-only publication hardening, recorded this hash; rebuilding source later can change hashes because compiler/toolchain details and build time affect the image. The hash identifies the tested artifact, not a promise of reproducible binary builds.

References: [Espressif C3 RMT](https://docs.espressif.com/projects/esp-idf/en/release-v5.4/esp32c3/api-reference/peripherals/rmt.html) and the actual 3.3.12 SDK `soc_caps.h` / `sdkconfig.h` inspected during the port.
