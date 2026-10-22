# Tested hardware and power

## Low-side switch

The owner transferred the same salvaged N-channel MOSFET from the working classic ESP32 setup. Its exact part marking could not be read. No specific replacement part is established by this project.

```text
stable tested 5 V ─────────────────── L+ of curtain

curtain L1− ───── drain  N-MOSFET
                         source ──── GND
GPIO ── ~220 Ω ── gate
                   │
                  10 kΩ
                   │
                  GND
```

Use GPIO18 for the classic firmware and GPIO5 for the C3 version. ESP32 GPIOs are logic outputs, not curtain power outputs. All controller/switch grounds share the same reference. Identify the actual transistor pinout; this drawing does not identify a package's pin numbers.

The new board's resistor measured about 0.21 on a 20 kΩ meter range, approximately 210 Ω, consistent with nominal 220 Ω. An earlier difference between two in-circuit resistance readings incorrectly suggested 330 Ω; that inference was withdrawn after direct measurement.

## The power failure that looked like a protocol failure

| Condition observed by owner | Result |
|---|---|
| Previous USB route, curtain disconnected | Approximately 4.9–5.0 V |
| Same route, curtain connected | 4.28–4.32 V at both board 5V and curtain L+ |
| Same route under test | Wrong colors, solid green or simultaneous flashing; missing fast drain pulses |
| MacBook USB-C charger, same project | 5 V under load; stable red reference |
| Full C3 firmware on that stable supply | Owner confirmed correct colors, effects and web operation |

The matching voltage at the board and L+ put the observed sag upstream of that measured connection. The exact contribution of cable, USB port, connectors and board power path was not separately measured. This is not evidence that all PC USB ports are unsuitable or that a particular charger brand is required.

Measure **under load**, not just with the curtain disconnected. Preserve the tested approximately 5 V operating condition; do not infer a different rated voltage from unrelated product listings. Required current and worst-case thermal behavior were not characterized. The software level limit is not a current limiter.

Connect/disconnect the curtain with supply power removed. The final setup uses one USB-C supply. Wiring and isolation for simultaneous independent supplies are outside this project's tested setup.

## Gate, drain and DC measurements

During pulsing, a multimeter can show an average gate voltage; an observed 1.5 V was initially mistaken for a static state until serial status showed that TX was running. After an explicit stop, the owner confirmed approximately 0 V gate and 4.37 V drain in that test condition.

Under the sagging supply, the analyzer showed drain LOW during normal fast transmission, HIGH when stopped, and an approximately 100 ms HIGH plateau for an intentional 100 ms gate-LOW diagnostic gap. This establishes a failure of the observed drain waveform in that condition, not the exact analog mechanism. No final drain capture was made after switching to the good supply.

Increasing C3 GPIO drive strength from 2 to 3 did not restore the drain waveform under the bad-power condition. The released firmware does not include that diagnostic change.

## Measurement practice

- Record probe location, polarity, channel number, supply condition, firmware and selected mode.
- Compare gate with gate, or explicitly invert digital polarity before comparison. Drain is the actual curtain input; a clean gate does not prove a clean drain.
- Long chained jumper leads and an uncertain crocodile contact were present in some tests. Short transitions changed after reseating the contact. Their exact cause remains unresolved.
- Check analyzer input ratings against actual voltages before probing. A logic analyzer cannot replace an analog scope for edge slew, ringing or voltage-level analysis.
- Preserve raw captures. A filtered diagnostic copy is not a clean raw measurement.
