#pragma once
// Copy to network_config.local.h, choose your own unique passphrase, then build.
// Keep the .local.h file private: it is ignored by Git and excluded from release ZIPs.
// Use constexpr char arrays (not char pointers). SSID: 1..32 bytes.
static constexpr char WIFI_SSID[] = "HelloFairy-Gordijn";
// This placeholder is deliberately rejected at compile time. Use 16..63 printable ASCII characters.
static constexpr char WIFI_PASSWORD[] = "SET_A_UNIQUE_PASSWORD_BEFORE_BUILDING";
