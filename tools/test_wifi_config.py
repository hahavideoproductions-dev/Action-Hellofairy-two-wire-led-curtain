"""Compile-only tests of Wi-Fi configuration guards. No board or real credentials used."""
from pathlib import Path
import argparse
import json
import secrets
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', default='g++', help='C++17-compatible GCC compiler executable')
    args = parser.parse_args()
    source = ROOT / 'firmware/esp32c3/led_gordijn_signal_lab_v13_c3'
    scratch = ROOT / 'generated'
    scratch.mkdir(exist_ok=True)
    random_key = secrets.token_urlsafe(48)[:63]
    cases = [
        ('missing_local_file', None, False),
        ('unmodified_example', (source / 'network_config.example.h').read_text(), False),
    ]
    for name, ssid, password, expected in [
        ('empty_key', 'TestAP', '', False),
        ('short_key', 'TestAP', random_key[:15], False),
        ('too_long_key', 'TestAP', random_key + 'xx', False),
        ('control_character', 'TestAP', random_key[:20] + '\n', False),
        ('embedded_nul', 'TestAP', random_key[:20] + '\0' + 'tail', False),
        ('empty_ssid', '', random_key[:20], False),
        ('too_long_ssid', 's' * 33, random_key[:20], False),
        ('valid_minimum', 'TestAP', random_key[:16], True),
        ('valid_maximum', 's' * 32, random_key, True),
    ]:
        text = ('#pragma once\nstatic constexpr char WIFI_SSID[] = ' + json.dumps(ssid) + ';\n'
                'static constexpr char WIFI_PASSWORD[] = ' + json.dumps(password) + ';\n')
        # Use a valid C++ octal NUL escape so the config guard, rather than the
        # C++ lexer rejecting a universal-character escape, exercises this case.
        text = text.replace(r'\u0000', r'\000')
        cases.append((name, text, expected))
    with tempfile.TemporaryDirectory(prefix='wifi-config-test-', dir=scratch) as directory:
        directory = Path(directory)
        assert directory.resolve().is_relative_to(scratch.resolve())
        shutil.copyfile(source / 'network_config.h', directory / 'network_config.h')
        (directory / 'check.cpp').write_text('#include "network_config.h"\nint main() { return 0; }\n')
        for name, local, expected in cases:
            header = directory / 'network_config.local.h'
            if header.exists():
                header.unlink()
            if local is not None:
                header.write_text(local, encoding='utf-8')
            result = subprocess.run([args.compiler, '-std=gnu++17', '-fsyntax-only',
                                     str(directory / 'check.cpp')], capture_output=True, timeout=30)
            assert (result.returncode == 0) == expected, f'Unexpected config-test result: {name}'
            print(f'PASS {name}', flush=True)
    print('PASS: missing/placeholder/invalid configurations rejected; valid private keys accepted. No firmware flashed.')


if __name__ == '__main__':
    main()
