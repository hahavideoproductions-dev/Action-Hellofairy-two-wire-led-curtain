"""Reproduce the 115 complete frames and 114 exact prefixes from raw originals."""
from pathlib import Path
import hashlib
import json
from analyze_capture import analyze_capture

ROOT = Path(__file__).resolve().parents[1]


def main():
    expected = json.loads((ROOT / 'evidence/original-protocol-analysis.json').read_text(encoding='utf-8'))
    captures = sorted((ROOT / 'captures/original').glob('*.sr'))
    assert len(captures) == len(expected) == 9
    baseline = {entry['file']: entry for entry in expected}
    full_count = short_count = 0
    for path in captures:
        old = baseline[path.name]
        assert hashlib.sha256(path.read_bytes()).hexdigest() == old['sha256'], path.name
        result = analyze_capture(path)
        assert result['complete_400_frames'] == old['complete_400_frames'], path.name
        assert result['bounded_high_low_disagreements'] == 0, path.name
        assert all(p['header'] == [0, 1] and p['residual_bits'] == 0 for p in result['packets'])
        if result['complete_400_frames']:
            short = [p for p in result['packets'] if p['pixels'] != 400]
            assert all(p['matches_first_full_prefix'] for p in short), path.name
            short_count += len(short)
        full_count += result['complete_400_frames']
        print(f"{path.name}: {result['complete_400_frames']} complete frames", flush=True)
    assert full_count == 115
    assert short_count == 114
    print('PASS: 9 unchanged originals; 115 complete frames; 114 exact short prefixes; all bounded headers 00 01.')


if __name__ == '__main__':
    main()
