# Reproduce the offline research

Python and NumPy are sufficient. The supplied tools do not access cameras, USB analyzers, serial ports or Wi-Fi.

```sh
python -m venv .venv
# Activate the environment using the command appropriate for your shell.
python -m pip install -r requirements.txt
python tools/verify_manifest.py
python tools/verify_dataset.py
python tools/verify_firmware.py
```

`verify_dataset.py` decodes all nine originals directly, verifies their hashes and checks 115 complete frames, `00 01`, agreement between HIGH/LOW classification and 114 exact shorter prefixes. Original captures are never modified.

`verify_firmware.py` checks the publication/original source provenance, protected code identity, common headers, C3 GPIO/RMT settings and ideal timing across 48-symbol refill boundaries. This does not execute ESP32 machine code or measure ISR latency. Firmware compile-time assertions run when you build the actual sketches.

## General capture decoding

```sh
python tools/analyze_capture.py 'captures/original/399 blauw 1 rood.sr'
python tools/analyze_capture.py captures/validation/c3_gpio5_reference_24mhz.sr --polarity gate --output generated/gate-decode.json
```

Use shell-appropriate quoting for filenames with spaces. Default channel is D0; `--bit 1` selects D1. `--polarity drain` is the default; gate captures must be inverted for comparison. Metadata is parsed for sample rate. Supported input is a sigrok `.sr` archive with one-byte packed digital samples; the supplied original files have eight probes and 12 MHz sampling.

The general decoder reports marker-bounded packets, full 400-pixel counts, leading bytes, pulse statistics, prefix matches and top RGB values. It decodes known short/long clusters; it is not a universal unknown-protocol recognizer. It explicitly distinguishes an empty/no-signal capture from useful decoded evidence.

## V13 content-aware timing model

```sh
python tools/analyze_v13.py captures/validation/c3_web_1.sr --polarity gate --output generated/web-timing.json
python tools/analyze_v13.py captures/validation/c3_gpio5_heart_24mhz.sr --polarity gate
```

This audit expects the **mode-2/generated V13 context**: a 400-pixel full block, matching 259-pixel prefix and guard context. It uses the shipped `capture_data.h` as the unchanged timing reference. It is not the right pass/fail model for original mode 0 or arbitrary startup commands. General decoding is still useful for those recordings.

The CLI performs only explicit channel selection and optional polarity inversion. No sample deletion or glitch filtering. It reconstructs each decoded payload with the V13 bit substitutions and fits the relative clock scale. Look at full-frame count, unexpected blocks, prefix matches, internal gaps and edge residual together; a single Boolean is not an analog guarantee.

```sh
python tools/verify_validation.py
```

This reruns the content-aware model over the seven selected passing C3 gate captures and compares the frame counts and anomaly result to the recorded evidence. The known bad-power and glitched classic traces are deliberately not promoted to passing cases.

## Adding your own measurements

Record board/core/build identity, firmware mode, policy, probe point, polarity, sample rate, supply voltage under load, Wi-Fi activity and whether any filtering was applied. Include the untouched `.sr`, not just a screenshot. Keep your private paths, usernames, Wi-Fi credentials and hardware identifiers out of published logs.

Use a separate output directory such as `generated/`, which is ignored by Git. Running the analysis does not alter the checked-in evidence. Recheck the package manifest after editing published files, or regenerate it deliberately for a new release.

## Publication privacy check

Run `python tools/audit_publication.py` before sharing the folder. It inspects source/text, file types and every sigrok archive metadata entry. A private `network_config.local.h` must not be part of the shared folder/ZIP; the scanner flags its presence even if Git ignores it. For a personal working checkout, keep your local config private and use a tracked-files-only export for distribution. See [the publication audit](PUBLICATION_AUDIT.md).
