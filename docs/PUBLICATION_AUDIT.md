# Publication privacy, Wi-Fi and safety review

Reviewed on 22 October 2026. Scope: the complete public folder and replacement GitHub ZIP, not the owner's private workspace or running controller. No firmware was flashed, no Wi-Fi settings were changed on the device, and no research captures were deleted.

## Findings and resolution

| Area | Finding | Action / result |
|---|---|---|
| Reported open AP | The phone had remembered its password; the owner confirmed this. Inspected source/API selected WPA2 for a non-empty passphrase. | Documentation distinguishes automatic reconnection from an open network. Live authentication mode was not remotely read during this review. |
| Shared demonstration password | The old package shipped a reusable shared key. It was not a discovered personal/home-network secret, but was unsuitable as a deployment default. | Removed from public source and current instructions. Users must provide their own ignored local configuration. |
| Configuration mistakes | An empty key could select an open AP in the underlying API. | Compile guards reject missing/placeholder/invalid config; explicit WPA2-PSK plus runtime auth-mode verification; failure disables the AP rather than enabling an open fallback. |
| Personal data and tokens | Full text/JSON/source review and pattern scans found no personal email, API token, private key, actual user-home path or unnecessary device MAC in the public package. | Neutral provenance placeholders and public example SSID retained; no personal credential file or compiled credential-bearing image is distributed. |
| Capture archives | 21 `.sr` archives inspected, including member names, CRC integrity and all metadata. | Metadata contains recording parameters and D0–D7 labels. No private serial IDs, accounts, paths or credentials found. Raw samples and hashes remain unchanged. |
| Other files | Source, scripts, JSON, Markdown, SVG, ignore/attribute files and license inspected. No photographic/EXIF, PDF, SDK package or binary image is bundled. | Original historical research is preserved. Scratch/cache and temporary test configs are excluded. |
| Hardware documentation | C3 GPIO5, approximately 220 Ω gate series resistor, 10 kΩ gate pull-down, source GND, drain L1−, stable tested 5 V to L+ agree with the final setup. | Classic GPIO18 is explicitly a separate target. Temporary GPIO4 tests are labeled. Unknown MOSFET identity and unmeasured current budget remain unknown. |
| Power | Previous PC USB route fell to 4.28–4.32 V under load; stable 5 V supply restored operation. | The documented failure remains a measured finding, not a reason to alter pulse timing. Single USB-C supply setup retained; no recommendation to raise voltage or assume dual-supply isolation. |
| License and external material | Standard MIT text and collective project copyright notice are present; owner selected MIT. | Own project material remains MIT. Vendor tools, SDK sources/binaries, patents, datasheets and third-party projects are linked/imported, not bundled or claimed under this license. No unlicensed third-party payload was identified in this package. |

## Exact allowed firmware changes

Only the publication copies of both targets changed:

- `network_config.h`: requires a private `network_config.local.h` and validates the configuration.
- `network_config.example.h`: new non-deployable example without a real password.
- AP initialization in `setupWeb`: explicit WPA2 request, readback and failure handling. Classic source adds the required Wi-Fi driver include.

The RMT callback, stop/start/queue logic, timing conversion, capture arrays, RGB protocol, mapping, animations, HTTP handlers and embedded web-page header are unchanged. Protected source fingerprints and original/publication hashes record this distinction. Original working source/image files outside the public folder remain unchanged.

## Verification

- Eleven compile-only config cases: missing file, unchanged example, empty/short/long password, control character, embedded NUL, invalid SSID lengths, valid minimum and maximum lengths.
- Both complete public targets compile with Arduino-ESP32 3.3.12 using randomly generated temporary test credentials; these were removed afterward. No image was flashed or bundled.
- C3: 1,254,571 app bytes, 39,288 static global bytes. Classic: 1,186,121 app bytes, 49,360 static global bytes. Dynamic replay allocation is additional.
- Source/protected-code integrity, nine original dataset regressions and seven selected C3 timing regressions are rechecked.
- Local Markdown destinations, publication manifest and ZIP integrity are checked.

See [machine-readable review evidence](../evidence/publication-security-checks.json) and the final [privacy scan](../evidence/privacy-scan.json). Existing hardware-test records identify the previous working build; they are not misrepresented as a hardware retest of the Wi-Fi-only patch.

## Remaining scope limits

No pattern scanner can prove absence of every possible secret, and this is not a legal ownership certification or formal penetration test. Findings are based on the actual supplied project material and its known provenance. Public references retain their original licenses and rights.

The web API remains local HTTP without independent user login/TLS. Every client admitted to the AP can control the curtain. Do not expose the controller to an untrusted network. See [Wi-Fi security](WIFI_SECURITY.md).

**Publication assessment:** suitable for public release as a research/source package after the listed checks pass. Before building, each user must choose a private passphrase. The privacy review does not require changing the owner's currently working firmware.
