"""Check the publication snapshot hashes. Offline, read-only."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]


def main():
    manifest = json.loads((ROOT / 'MANIFEST_SHA256.json').read_text(encoding='utf-8'))
    for name, expected in manifest.items():
        path = (ROOT / name).resolve()
        assert path.is_relative_to(ROOT), name
        assert path.is_file(), f'Missing: {name}'
        assert hashlib.sha256(path.read_bytes()).hexdigest() == expected, f'Changed: {name}'
    print(f'PASS: {len(manifest)} publication files match the snapshot manifest.')


if __name__ == '__main__':
    main()
