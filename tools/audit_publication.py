"""Conservative offline privacy/package scan, including sigrok metadata. Not a secret-proof guarantee."""
from pathlib import Path, PurePosixPath
import argparse
import configparser
import hashlib
import json
import re
import zipfile

ROOT = Path(__file__).resolve().parents[1]
SKIP_DIRS = {'.git', '.venv', 'venv', '__pycache__', 'generated', 'build', '.pio'}
TEXT_SUFFIXES = {'.md', '.json', '.py', '.h', '.ino', '.txt', '.svg'}
SPECIAL_TEXT = {'LICENSE', '.gitignore', '.gitattributes'}
PATTERNS = {
    'absolute_user_or_machine_path': re.compile(r'(?i)(?<![a-z0-9])(?:[a-z]:[\\/]|/(?:Users|home)/)[^\s"<>]+'),
    'email_address': re.compile(r'(?i)[a-z0-9_.+\-]+@[a-z0-9.\-]+\.[a-z]{2,}'),
    'device_mac_address': re.compile(r'(?i)(?:[0-9a-f]{2}:){5}[0-9a-f]{2}'),
    'github_style_token': re.compile(r'(?:gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})'),
    'api_style_token': re.compile(r'\bsk-(?:proj-)?[A-Za-z0-9_-]{20,}'),
    'private_key_block': re.compile(r'-----BEGIN [A-Z ]*PRIVATE KEY-----'),
    'credential_assignment': re.compile(r'''(?i)\b(?:api[_-]?key|access[_-]?token|secret|password|passphrase)\b\s*[:=]\s*["'][^\n"']{8,}["']'''),
}


def scan_text(text, name, findings):
    for label, pattern in PATTERNS.items():
        if pattern.search(text):
            findings.append(dict(file=name, category=label))
    # A literal deployment password may only be the deliberately rejected example.
    for password in re.findall(r'WIFI_PASSWORD\s*\[\s*\]\s*=\s*"([^"]*)"', text):
        if password != 'SET_A_UNIQUE_PASSWORD_BEFORE_BUILDING':
            findings.append(dict(file=name, category='literal_wifi_password'))


def audit():
    findings = []
    file_counts = {}
    archives = []
    scanned_files = 0
    for path in sorted(ROOT.rglob('*')):
        relative = path.relative_to(ROOT)
        if not path.is_file() or any(part in SKIP_DIRS for part in relative.parts):
            continue
        name = relative.as_posix()
        scanned_files += 1
        file_counts[path.suffix or '<no suffix>'] = file_counts.get(path.suffix or '<no suffix>', 0) + 1
        if path.name == 'network_config.local.h' or path.name.startswith('.env') or path.suffix in {'.key', '.pem', '.p12', '.pfx'}:
            findings.append(dict(file=name, category='private_configuration_file_present'))
            continue
        if path.suffix == '.sr':
            with zipfile.ZipFile(path) as archive:
                assert archive.testzip() is None, name
                for member in archive.namelist():
                    member_path = PurePosixPath(member)
                    assert not member_path.is_absolute() and '..' not in member_path.parts, name
                    assert member in {'metadata', 'version'} or re.fullmatch(r'logic-1-\d+', member), (name, member)
                metadata = archive.read('metadata').decode('utf-8')
                scan_text(metadata, name + ':metadata', findings)
                parser = configparser.ConfigParser()
                parser.read_string(metadata)
                expected_keys = {'capturefile', 'total probes', 'samplerate', 'unitsize', 'total analog'}
                for section in parser.sections():
                    for key, value in parser[section].items():
                        if section == 'global' and key == 'sigrok version':
                            continue
                        if section != 'device 1':
                            findings.append(dict(file=name, category='unexpected_metadata_section'))
                        elif re.fullmatch(r'probe\d+', key):
                            if not re.fullmatch(r'D[0-7]', value):
                                findings.append(dict(file=name, category='unexpected_probe_label'))
                        elif key not in expected_keys:
                            findings.append(dict(file=name, category='unexpected_metadata_field'))
                archives.append(dict(file=name, sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                                     members=len(archive.namelist()), metadata_checked=True))
        elif path.suffix in TEXT_SUFFIXES or path.name in SPECIAL_TEXT:
            scan_text(path.read_text(encoding='utf-8-sig'), name, findings)
        else:
            findings.append(dict(file=name, category='unexpected_file_type'))
    return dict(status='passed' if not findings else 'review_required', files_scanned=scanned_files,
                file_types=file_counts, sigrok_archives_checked=len(archives), findings=findings,
                archives=archives,
                limitations='Pattern and format checks cannot prove absence of every secret, personal detail or copyright issue. Human content/provenance review is also required.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = audit()
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    print(json.dumps({key: result[key] for key in ['status', 'files_scanned', 'sigrok_archives_checked', 'findings']}, indent=2))
    if result['findings']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
