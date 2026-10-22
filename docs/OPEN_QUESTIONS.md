# Open questions and related research

## Not identified

- Exact LED/pixel receiver IC and official protocol name.
- Meaning of the leading `00 01`.
- Physical receiver topology and how positions are stored or assigned.
- Complete cold-start sequence, latch rules, reset behavior and possible other commands.
- Purpose/necessity of the shorter prefix blocks.
- Formal voltage/timing tolerances and brightness range beyond the tested 0–31 software limit.

The original controller PCB was marked **KR-026-R1**. The owner read its large 16-pin chip as `C07E8C` (possibly `C07EBC`) and `X0F119`. This is the original controller-board chip near an antenna and 24 MHz crystal, **not an identified pixel IC**. Manufacturer and marking interpretation were not established.

## Dated public-source investigation

The [15 October identification report](history/2026-10-15-protocol-identification.nl.md) preserves the research and its access limitations. It is historical research, not an exhaustive or continuously updated search.

PowerMOS RGB power-line-control families, especially P9874 and some P9866 variants with an address space large enough for 400 pixels, were architectural candidates. No matching combination of exact timing, leading bytes, marker and 400-pixel framing was established. There is no demonstrated manufacturer relationship between Hello Fairy and PowerMOS.

Relevant sources for further work:

- [PowerMOS product catalog](https://powermos.com.tw/en/products), [applications](https://powermos.com.tw/en/solutions) and [technology](https://powermos.com.tw/en/technology).
- [PowerMOS CN113873717A](https://patents.google.com/patent/CN113873717A/zh): a related short/long power-line coding direction; not proof of this wire format.
- [CN106211433A](https://patents.google.com/patent/CN106211433A/zh): a related but differently framed/coded two-wire system in the historical comparison.
- [Semisilicon US9380662B1](https://patents.google.com/patent/US9380662B1/en) and [US9930734B2](https://patents.google.com/patent/US9930734B2/en): architectural/address-programming references, not identified parts in this curtain.
- [CN108650751A](https://patents.google.com/patent/CN108650751A/zh): another power/ground-modulated RGB architecture.
- [hello_fairy_ble](https://github.com/nzrutman/hello_fairy_ble): research at the original controller's BLE command layer, which is a different interface from the measured curtain power-line waveform.
- [cpldcpu: RGB LEDs with only power lines](https://cpldcpu.com/2022/01/23/controlling-rgb-leds-with-only-the-powerlines-anatomy-of-a-christmas-light-string/): related two-wire lighting research; the system compared in the historical report used a different format.

External pages and patents are not included or relicensed here. Some historical sources were accessible only as indexed excerpts; the original report explicitly records those limits. These links are leads for readers to verify, not newly established chip identifications.

## Most useful contributions

Clear pixel-IC photographs or datasheets, a truly matching primary transmit specification, calibrated gate/drain analog captures on a stable supply, controlled startup recordings and independent reproductions on another curtain would be especially valuable. Report your exact product and test conditions; brand name alone does not establish compatibility.

Do not try undocumented address-burning/programming sequences merely because a candidate patent mentions them. This project has not validated such commands for the tested curtain.
