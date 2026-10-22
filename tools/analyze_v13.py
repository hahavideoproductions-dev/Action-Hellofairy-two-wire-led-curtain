"""Content-aware V13 mode-2/generated-context timing audit. No filtering or hardware access."""
from pathlib import Path
import argparse
import hashlib
import json
import tempfile
import zipfile
from signal_analysis import read_sr
from v13_timing import audit
from analyze_capture import display_path


def analyze_v13(path, bit=0, polarity='drain'):
    path = Path(path)
    signal, hz, _ = read_sr(path, bit)
    if polarity == 'gate':
        signal = signal ^ 1
    elif polarity != 'drain':
        raise ValueError('Polarity must be drain or gate')
    # Existing model expects normalized D0 drain. Preserve every sample in time.
    # Keep scratch files in the documented ignored output folder, including on
    # sandboxed Windows hosts whose system TEMP directory may be inaccessible.
    scratch = Path(__file__).resolve().parents[1] / 'generated'
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hello-fairy-audit-', dir=scratch) as directory:
        assert Path(directory).resolve().is_relative_to(scratch.resolve())
        normalized = Path(directory) / 'normalized.sr'
        with zipfile.ZipFile(normalized, 'w', compression=zipfile.ZIP_STORED) as archive:
            archive.writestr('version', '2')
            archive.writestr('metadata', '[global]\nsigrok version=0.5.2\n\n[device 1]\n'
                             f'capturefile=logic-1\ntotal probes=1\nsamplerate={int(hz)} Hz\n'
                             'unitsize=1\nprobe1=normalized_drain\n')
            archive.writestr('logic-1-1', signal.tobytes())
        result = audit(normalized)
    result.update(source=display_path(path), sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                  channel_bit=bit, measured_polarity=polarity,
                  normalization='Channel selection and optional gate XOR 1 only; no filtering',
                  timing_model='Decoded payload re-encoded with V13 original widths; per-block relative clock fit; normalized drain polarity',
                  scope='Only measured mode-2/generated full+259-prefix contexts')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--bit', type=int, default=0, choices=range(8))
    parser.add_argument('--polarity', choices=['drain', 'gate'], default='drain')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = analyze_v13(args.capture, args.bit, args.polarity)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        keys = ['source', 'sample_rate', 'full_frame_count', 'prefix_count', 'unexpected_blocks',
                'internal_gaps', 'fitted_edge_error_us', 'no_anomaly_in_captured_window', 'normalization']
        print(json.dumps({key: result[key] for key in keys}, indent=2))


if __name__ == '__main__':
    main()
