#pragma once
// Publication-only configuration: no shared/default AP password is shipped.
#if __has_include("network_config.local.h")
#include "network_config.local.h"
namespace hf_wifi_config {
constexpr bool equal(const char *a, const char *b) {
  while (*a && *a == *b) { ++a; ++b; }
  return *a == *b;
}
constexpr unsigned length(const char *text) {
  unsigned count = 0;
  while (text[count]) ++count;
  return count;
}
constexpr bool printable(const char *text) {
  while (*text) {
    if (static_cast<unsigned char>(*text) < 32 || static_cast<unsigned char>(*text) > 126) return false;
    ++text;
  }
  return true;
}
}
static_assert(sizeof(WIFI_SSID) >= 2 && sizeof(WIFI_SSID) <= 33,
  "WIFI_SSID must be a constexpr char array containing 1..32 bytes.");
static_assert(sizeof(WIFI_PASSWORD) >= 17 && sizeof(WIFI_PASSWORD) <= 64,
  "Set a unique 16..63-character WPA2 passphrase in network_config.local.h.");
static_assert(hf_wifi_config::length(WIFI_SSID) == sizeof(WIFI_SSID)-1, "SSID must not contain embedded NUL bytes.");
static_assert(hf_wifi_config::length(WIFI_PASSWORD) == sizeof(WIFI_PASSWORD)-1, "Passphrase must not contain embedded NUL bytes.");
static_assert(hf_wifi_config::printable(WIFI_PASSWORD), "Use printable ASCII for the WPA2 passphrase.");
static_assert(!hf_wifi_config::equal(WIFI_PASSWORD, "SET_A_UNIQUE_PASSWORD_BEFORE_BUILDING"),
  "Replace the example placeholder with your own unique passphrase.");
#else
#error "Copy network_config.example.h to network_config.local.h and set your own unique WiFi passphrase before building."
#endif
