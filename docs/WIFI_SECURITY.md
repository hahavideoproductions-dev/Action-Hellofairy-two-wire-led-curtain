# Private Wi-Fi configuration and scope

## Why the owner did not see a password prompt

The first public package contained a shared demonstration passphrase. In the inspected Arduino-ESP32 3.3.12 code, `softAP` defaults to `WIFI_AUTH_WPA2_PSK` when given a non-empty valid passphrase. The owner later confirmed that the phone had saved the password. No password prompt was therefore not evidence of an open AP. Earlier serial records did not include authentication-mode readback; this review did not reconnect to or flash the working controller.

The publication source is now more explicit and no longer ships a shared password. The owner's existing device is left unchanged.

## Configure your own secured AP

In either sketch folder:

1. Copy `network_config.example.h` to `network_config.local.h` beside the `.ino` file.
2. Replace the deliberately rejected placeholder with a **unique 16–63-character printable ASCII passphrase**. Prefer a randomly generated password from a password manager; structural length checks do not measure entropy.
3. Optionally change the example SSID. Keep it to 1–32 bytes and avoid including personal information. The unchanged web UI’s generic reconnect hint names the example SSID; if you customize it, use your configured SSID instead.
4. Build and flash using [the firmware instructions](FIRMWARE.md).

Use the example's `constexpr char ...[]` declarations, not pointers. The wrapper rejects missing configuration, unchanged placeholders, short/long passwords, control characters and embedded NUL bytes. There is intentionally no out-of-the-box universal password and no open-network fallback.

Git ignores `network_config.local.h`, but ignoring a file does not untrack one already committed. Check before publishing:

```sh
git ls-files '*network_config.local.h'
```

The command should print nothing. If a real secret was already pushed, remove it from tracking/history as appropriate and rotate it; merely adding an ignore rule does not revoke a password. Do not distribute your compiled image if it contains a private key you want to keep secret. ESP32 firmware/physical flash access is outside the privacy guarantee of this source package.

## Runtime behavior of the publication version

- Explicit WPA2-PSK AP initialization.
- Authentication-mode readback before HTTP starts; the AP is disabled if the check fails.
- No logging of passphrase contents.
- Same local SSID example, AP channel, maximum clients, C3 radio-power setting, HTTP handlers and embedded web UI.
- Configuration occurs before RMT starts, as before. No application settings/credential writes are added during streaming.

Changing source does not update a board already running an earlier image. The owner specifically requested that the working controller remain untouched during this review.

## Local-control threat model

WPA2 restricts network access; the HTTP UI/API has no separate login or TLS. Anyone admitted to this AP can control the curtain. Do not expose or port-forward it to an untrusted LAN or the internet. It is a local hobby-controller interface, not a multi-user or internet-hardened service. The review deliberately does not redesign the working web application.

## Verification

The config guards have compile-only positive/negative tests:

```sh
python tools/test_wifi_config.py --compiler g++
```

A C++17-capable GCC compiler is needed; the Espressif C3 compiler can also be passed with `--compiler`. Test credentials are randomly generated, used only in scratch files and never flashed. Full publication builds are checked with Arduino-ESP32 3.3.12; no hardware reflash is part of the privacy review.

The API behavior was checked against the locally installed official `WiFiAP.h`, `WiFiAP.cpp` and `AP.cpp` for Arduino-ESP32 3.3.12. The MIT source package does not bundle those SDK files.
