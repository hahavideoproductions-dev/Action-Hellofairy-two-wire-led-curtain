# Evidence and limits

The recorded C3 port is functionally validated on the owner's device. The later publication-only Wi-Fi hardening is compile-tested and has not been flashed; the protected timing/protocol/rendering code is unchanged. This document keeps offline arithmetic, actual digital measurements and visual confirmation separate.

## Evidence layers

| Finding | Evidence | Limit |
|---|---|---|
| 400 × 24-bit pixel data and `00 01` | Nine original raw captures; 115 complete blocks | Does not identify the IC or all command types |
| Short packets match full prefixes | 114 bounded shorter packets in recordings with complete frames | Does not prove their purpose or latch requirements |
| RGB byte interpretation | Uniform-color captures, isolated first/last red pixels, later visual patterns | Only working values up to 31 established |
| Physical `(19-x)*20+y` mapping | Owner confirmed endpoints, uniform vertical bands and moving pattern | Not individual electrical identification of all 400 pixels |
| Generated context preserves non-payload data | Compile-time checks and offline encoding checks | Not a latency measurement |
| C3 48-symbol refill preserves ideal edge sequence | Offline arithmetic and unchanged callback | Not a worst-case ISR proof |
| Frames remain continuous during phone tests | Selected short raw gate captures | Not arbitrary Wi-Fi workload coverage |
| Final colors/effects/web work | Owner's explicit final confirmation on stable 5 V | No long-duration soak or calibrated final analog recording |

## Selected C3 raw captures

See [measurement index](../captures/validation/index.json) for exact probe location, polarity, conditions, hashes and recorded analyses. All are raw captures; generated audit copies do not replace them.

| Case | Sample rate / duration | Full / prefix | Result |
|---|---|---:|---|
| GPIO4 mode-2 reference | 12 MHz / 1 s | 9 / 10 | No unexpected blocks or internal gaps |
| GPIO4 heart | 12 MHz / 1 s | 12 / 11 | No unexpected blocks or internal gaps |
| GPIO4 web operation 1 | 12 MHz / 5 s | 51 / 51 | No unexpected blocks or internal gaps |
| GPIO4 web operation 2 | 12 MHz / 5 s | 53 / 53 | No unexpected blocks or internal gaps |
| GPIO4 web operation 3 | 12 MHz / 5 s | 57 / 56 | No unexpected blocks or internal gaps |
| GPIO5 gate mode-2 reference | 24 MHz / 2 s | 19 / 20 | Raw audit passed; max fitted edge residual about 0.194 µs |
| GPIO5 gate heart | 24 MHz / 2 s | 23 / 23 | Raw audit passed; max fitted edge residual about 0.196 µs |

The GPIO4 phone cases total 161 full frames and 160 prefixes. A phone was connected, and serial snapshots showed effect changes. Individual HTTP requests were not independently timestamped. The curtain was disconnected for these gate tests. They test streaming under radio/UI activity, not the loaded drain circuit.

The timing model re-encodes the decoded payload and fits relative clock scale before comparing edges. It does not confuse content-dependent duration with pulse error. GPIO4 maxima were approximately 0.083 µs at 12 MHz, near one sample. No clock source was independently calibrated.

## Glitches and filtering

Some earlier gate/contact tests and classic ESP32 drain captures contained very short extra transitions. Reseating a crocodile contact changed their occurrence. Their analog cause was not established.

The included classic phone capture is explicitly **not a clean raw pass**. A historical diagnostic copy filled isolated one-sample LOW islands and recovered plausible frames; that is conditional evidence only. Neither the general decoder nor the V13 CLI silently removes glitches.

Failed raw captures and power-sag records are retained to avoid presenting only successful windows. A decoder returning no unexpected packets when there are **zero packets at all** is not a pass. The tools' summaries expose this distinction.

## Power investigation and final functional test

During the failing loaded tests, L+ and the board's 5V pin measured approximately 4.28–4.32 V. The drain was digitally LOW during fast TX, HIGH when stopped, and HIGH during a deliberate long gate-LOW gap. Changing Wi-Fi state, removing analyzer leads, restarting/powercycling and increasing GPIO drive did not establish a working setup in that condition.

Changing to the owner's MacBook USB-C supply held approximately 5 V and restored stable red. The full C3 firmware, including Wi-Fi, was then reflashed and its identity/status verified over COM6. The owner explicitly confirmed that colors, effects and web control worked properly on the stable supply.

This establishes a real power-route problem. It does not identify the exact analog mechanism or allocate losses between the old cable, port, connectors and board. There was no new final drain capture on the stable supply. The successful C3 app's identity is recorded in [final-c3-status.json](../evidence/final-c3-status.json).

## What is not claimed

No complete manufacturer protocol specification, universal product compatibility, guaranteed timing margins, maximum power budget, arbitrary 0–255 brightness support, proven cold-start programming, permanent-address proof or all-load underrun guarantee. No final long-duration soak test was recorded.

Historical Dutch reports are dated snapshots. Their statements that later work was “pending” are superseded by this document and the final owner confirmation, not silently rewritten as earlier measurements.
