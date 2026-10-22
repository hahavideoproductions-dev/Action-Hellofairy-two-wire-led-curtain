"""Re-run selected passing raw C3 gate captures with the published V13 model."""
from pathlib import Path
import gc
import json
from analyze_v13 import analyze_v13

ROOT = Path(__file__).resolve().parents[1]
PASSING = {'c3_gate_reference_12mhz', 'c3_gate_heart_12mhz', 'c3_web_1', 'c3_web_2',
           'c3_web_3', 'c3_gpio5_reference_24mhz', 'c3_gpio5_heart_24mhz'}


def main():
    index = json.loads((ROOT / 'captures/validation/index.json').read_text(encoding='utf-8'))
    selected = [entry for entry in index if entry['name'] in PASSING]
    assert len(selected) == 7
    for entry in selected:
        expected = json.loads((ROOT / entry['analysis']).read_text(encoding='utf-8'))
        result = analyze_v13(ROOT / entry['file'], entry['channel_bit'], entry['polarity'])
        assert result['no_anomaly_in_captured_window'], entry['name']
        for key in ('full_frame_count', 'prefix_count', 'unexpected_blocks'):
            assert result[key] == expected[key], (entry['name'], key)
        assert not result['internal_gaps']
        print(f"PASS {entry['name']}: {result['full_frame_count']} full / {result['prefix_count']} prefix", flush=True)
        del result
        gc.collect()
    print('PASS: all seven selected raw gate windows reproduce their recorded V13 checks. No filtering.')


if __name__ == '__main__':
    main()
