# Capture files

`original/` holds the nine original captures, all 12 MHz and originally measured on drain D0. Filenames are Dutch and retained for provenance. Four contain complete 400-pixel frames; the others still document useful colors, shorter packets or capture-edge truncation.

`validation/` holds selected raw captures from later tests. See [index.json](validation/index.json) before using any file: some measure gate, some drain, some are known failures, and sample rates differ. The clean C3 gate tests had the curtain disconnected. The bad-power tests had the curtain connected. The final successful functional test on stable power was not accompanied by a new drain capture.

The raw `.sr` files are unmodified. They contain digital threshold crossings, not analog waveforms. Do not infer a voltage amplitude from their binary levels. A constant trace or no decoded packets is not a timing pass.

Raw originals expand to tens of millions of samples but compress well because their data is repetitive. Analysis memory use is larger than archive size. No Git LFS is needed for these selected small archives.
