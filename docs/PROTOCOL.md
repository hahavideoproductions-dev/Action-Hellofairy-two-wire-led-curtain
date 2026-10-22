# Measured two-wire interface

These notes describe the observed wire format on one curtain. They are not a manufacturer specification. Measurements must distinguish **gate**, **drain/L1−** and the **voltage across the curtain**.

## Signal definitions

The original captures measured D0 at the MOSFET drain, relative to controller GND. With the tested low-side N-MOSFET:

```text
gate HIGH → MOSFET on  → drain LOW  → higher voltage across the curtain
gate LOW  → MOSFET off → drain rises, according to the load and circuit
Vcurtain = V(L+) - V(L1−)
```

An ideal gate waveform is the logical inverse of drain. Real analog edges need not be ideal inverses. A digital analyzer records threshold crossings, not voltage, edge slew or receiver supply retention.

## Data symbols

The following typical medians are measured at **drain D0** in the original 12 MHz captures:

| Decoded bit | HIGH | Following LOW | Total |
|---|---:|---:|---:|
| 0 | 2.917 µs | 2.333 µs | 5.250 µs |
| 1 | 4.917 µs | 5.500 µs | 10.417 µs |

Both halves are short for 0 and long for 1. This is **variable symbol duration**, not constant-period duty-cycle encoding. Frequencies measured over a run of zeros or ones therefore do not establish a fixed baud rate.

The offline decoder uses 46 original samples, or 3.8333 µs, as the short/long discrimination threshold. This is an analysis threshold between observed clusters, not a specified receiver threshold. Original sample resolution is 83.333 ns. Measured timing ranges are not guaranteed acceptance limits.

![Observed drain symbols](waveforms.svg)

## Complete frame

```text
drain LOW marker (~38.8 µs)
16 leading bits = 00 01 (hex)
400 × [R byte, G byte, B byte], bytes MSB first
terminal HIGH/guard before the next LOW marker
```

The body contains 9,616 bits: 16 leading bits plus 9,600 pixel bits. A marker-to-marker full block contains 19,234 alternating level runs when represented by the firmware's capture arrays. The terminal HIGH is not another payload bit.

`00 01` is a consistently observed value. Its interpretation as command, starting address, count or other fields is unresolved. No explicit per-pixel address or marker every 20 pixels is established in these frames. No separate checksum is visible in this particular interpretation; other commands may differ.

The long **LOW drain** marker corresponds to **HIGH gate**, not a proven power-off reset. Calling it a WS2812 reset would assign the wrong polarity and an unproven meaning.

## RGB evidence

Complete recordings decode to:

- Red reference: `(30, 0, 0)` at all 400 positions.
- Blue reference: `(0, 0, 30)` at all 400 positions.
- First-marker test: `(31, 0, 0)` at index 0, `(0, 0, 31)` elsewhere.
- Last-marker test: `(31, 0, 0)` at index 399, `(0, 0, 31)` elsewhere.

The isolated first/last red pixels, uniform color captures, later generated patterns and final C3 color tests support the working RGB interpretation. There are three **eight-bit bytes per pixel**, but values above 31 were not validated. Do not equate byte width with established brightness range.

## Repetition and shorter blocks

The long original recordings alternate full frames with shorter, independently marker-bounded packets. In the relevant original dataset, all 114 short packets exactly match the corresponding full payload prefix. Short-packet lengths vary across recordings and cycles; they are not all capture truncations.

Full-frame marker starts are roughly 100 ms apart in the uniform-color recordings. This does not make 100 ms a universal fixed frame period. Data duration depends on its number of ones.

A plausible explanation is that the original controller starts another copy and restarts around a scheduling boundary. This is a **hypothesis**, not a proven latch or addressing rule. The driver preserves captured context instead of assuming these blocks are unnecessary.

The generated V13 modes use the measured mode-2 context:

- One 400-pixel full frame.
- One matching 259-pixel prefix.
- The original marker/guard context, for 31,702 runs in total.

Both payloads are updated from the same RGB image. Other original replay modes retain their own captured context. In particular, the blue reference does not contain proof of a complete subsequent controller cycle.

## Exact replay and generated bits

The source arrays hold integer durations in **12 MHz sample units**. Replay preserves individual measured widths. The generated encoder copies the source context and changes only bits whose value changes:

| Changed bit | Drain HIGH samples | Following LOW samples |
|---|---:|---:|
| 0 | 35 | 28 |
| 1 | 59 | 66 |

Those are the implementation's measured-data substitutions, not newly determined universal nominal timings. Bits whose value is unchanged retain their original captured durations.

The RMT clock is 40 MHz. Edge positions follow `round(edge_samples × 10 / 3)` with a modulo-three carry retained across refills and contexts. Ideal edge rounding error is at most 8.334 ns; this is an arithmetic bound, not electrical measurement precision.

## Physical mapping

Viewed from the owner's confirmed front side, with `(0,0)` at the top left:

```text
index = (19 - x) * 20 + y
```

Columns run right to left; every column runs top to bottom. This is not serpentine. Address 0 is top right and address 399 bottom left. Bands and a moving pattern were visually confirmed. This does not mean every pixel was independently electrically identified, and viewing the curtain from its back mirrors the appearance.

## Still unknown

Pixel IC, official protocol name, receiver topology, address storage/programming, cold-start requirements, exact latch/reset behavior, voltage thresholds, analog tolerances and maximum brightness are unresolved. See [open questions](OPEN_QUESTIONS.md).
