# Research history and lessons

The working firmware was reached by comparing actual captures, code and physical behavior. Earlier experiments are not a second supported driver API.

## Before reliable RGB generation

Early firmware replayed fragments labelled by color. Analysis later showed that several red/green/blue tables were only partial packets, not complete 400-pixel color frames. A color filename was not proof of frame completeness.

An early generated approach assumed familiar addressable-LED framing, omitted the observed 16 leading bits and used incorrect long-bit timing. Those assumptions were rejected. The measured code has two short halves for zero and two long halves for one.

Rounding every source interval independently also accumulated timing error. The reliable replay uses cumulative edge rounding with phase carry rather than introducing a small one-direction error at every edge.

## V8–V13

The later replay kept complete original contexts, including shorter blocks, and used an internal-RAM/IRAM streaming RMT callback within one transaction. This avoided an intentional task-level pause at every normal frame boundary.

Generated RGB updates were added by modifying only payload bits in a captured context. Buffer ownership was separated so complete/prefix payloads change together. Endpoint-marker tests, vertical bands and moving patterns established the physical matrix mapping.

V13 added a local Wi-Fi web interface and effects. The original classic source is preserved here. Some original source/report comments say that later tests had not happened yet; they are dated statements, superseded by the evidence index and validation summary.

## C3 port

The working encoder did not need to be replaced: it already supported streaming past a finite hardware buffer. The C3 port reduced the RMT allocation to its two 48-symbol TX blocks, changed GPIO18 to GPIO5, retained the measured timing and validated short streams under web use.

An initially invisible AP became discoverable with lower radio transmit power. This is the recorded successful setting on this device; the exact RF cause was not established.

Then loaded tests showed wrong colors despite plausible gate captures. Firmware-only investigations included exact original replay, Wi-Fi disabled, stops/restarts and stronger GPIO drive. Direct drain measurements showed the fast wire-level signal was missing under the failing condition.

The owner measured approximately 5 V unloaded but 4.28–4.32 V with the curtain. A different USB-C supply maintained 5 V and restored correct red. Reflashing the full C3 build and testing colors/effects/web on that supply completed the functional port. Timing was not changed to compensate for supply sag.

## Practical lessons

- Preserve raw data and distinguish a physical measurement from a filtered reconstruction.
- A screenshot, constant glow or average-frequency reading does not prove valid RGB commands.
- Source CRC and “encoded” counters do not prove a healthy wire waveform.
- A good gate capture does not establish correct drain voltage.
- DC measurements during pulsing may be average values. Confirm STOPPED after the current boot.
- Simultaneous LED color problems can be power-related; measure at the actual load.
- A functional success is valuable, but it does not identify the receiver chip or replace analog margin testing.

The dated [Dutch lab reports](history/README.md) retain more detail, including failed and inconclusive tests.
