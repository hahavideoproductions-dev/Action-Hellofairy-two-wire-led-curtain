"""Verify published source identity and offline C3 refill arithmetic. No compilation or hardware."""
from pathlib import Path
import hashlib
import json
import re
import numpy as np

ROOT = Path(__file__).resolve().parents[1]


def main():
    provenance = json.loads((ROOT / 'evidence/source-provenance.json').read_text(encoding='utf-8'))
    for entry in provenance['files']:
        assert hashlib.sha256((ROOT / entry['file']).read_bytes()).hexdigest() == entry['sha256'], entry['file']
        if not entry['file'].endswith(('.ino', 'network_config.h')):
            assert entry['sha256'] == entry.get('original_sha256', entry['sha256']), entry['file']
    classic = ROOT / 'firmware/esp32/led_gordijn_signal_lab_v13'
    c3 = ROOT / 'firmware/esp32c3/led_gordijn_signal_lab_v13_c3'
    for header in classic.glob('*.h'):
        assert header.read_bytes() == (c3 / header.name).read_bytes(), header.name
    old = (classic / 'led_gordijn_signal_lab_v13.ino').read_text(encoding='utf-8-sig')
    new = (c3 / 'led_gordijn_signal_lab_v13_c3.ino').read_text(encoding='utf-8-sig')
    for target, text in [('esp32', old), ('esp32c3', new)]:
        prefix = text[:text.index('static void setupWeb() {')].replace('#include "esp_wifi.h"\n', '')
        assert hashlib.sha256(prefix.encode()).hexdigest() == provenance['protected_sketch_prefix_sha256'][target]
        assert 'WIFI_AUTH_WPA2_PSK' in text and 'verifiedAP.ap.authmode!=WIFI_AUTH_WPA2_PSK' in text
    for start, end in [('static size_t IRAM_ATTR encodeReplay', '// CRC of source'),
                       ('static bool startReplay', 'static void help')]:
        assert old[old.index(start):old.index(end)] == new[new.index(start):new.index(end)], start
    assert 'OUTPUT_PIN = GPIO_NUM_5' in new
    assert 'HW_SYMBOLS = 96' in new and 'RMT_HZ = 40000000' in new
    assert 'config.intr_priority = 3' in new
    text = (c3 / 'capture_data.h').read_text(encoding='utf-8-sig')
    for name, body in re.findall(r'uint16_t\s+(capture_\w+)\[\].*?\{(.*?)\};', text, re.S):
        runs = np.array([int(x) for x in re.findall(r'\d+', body)], dtype=np.int64)
        assert len(runs) % 2 == 0
        stream = np.tile(runs, 3)
        edges = np.r_[0, np.cumsum(stream)]
        ideal = (edges * 10 + 1) // 3
        phase = 0
        output = []
        for offset in range(0, len(stream), 96):
            for value in stream[offset:offset + 96]:
                value = int(value)
                output.append(((phase + value) * 10 + 1) // 3 - (phase * 10 + 1) // 3)
                phase = (phase + value) % 3
        assert np.array_equal(output, np.diff(ideal)), name
        assert min(output) > 0 and max(output) <= 32767
        assert float(np.abs(ideal * 3 - edges * 10).max() * 25 / 3) <= 8.334
    print('PASS: publication source hashes, protected code unchanged, WPA2 guard present; C3 GPIO5/96 symbols; exact ideal edges across 48-symbol refills.')
    print('This does not measure interrupt latency, analog waveforms or supply behavior.')


if __name__ == '__main__':
    main()
