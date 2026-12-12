#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Copy a unit test run and its evidence into a new review directory."""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

from production_record import read_json, valid_id, nonempty_string


def package(record_path, evidence_root, destination):
    record = read_json(record_path)
    if not isinstance(record, dict) or not isinstance(record.get('tests'), list) or not record['tests']:
        raise ValueError('record must contain a nonempty tests list')
    root = Path(evidence_root).resolve()
    if not root.is_dir():
        raise ValueError('evidence root is not a directory')
    evidence = []
    seen = set()
    for index, test in enumerate(record['tests'], 1):
        if not isinstance(test, dict) or not valid_id(test.get('id')) or test['id'] in seen:
            raise ValueError('invalid or duplicate test id')
        seen.add(test['id'])
        if not nonempty_string(test.get('status')) or not nonempty_string(test.get('evidence')):
            raise ValueError('each test needs a status and evidence path')
        path = (root / test['evidence']).resolve()
        if not path.is_relative_to(root) or not path.is_file():
            raise ValueError('evidence must be a file inside the evidence root')
        data = path.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if 'evidence_sha256' in test and test['evidence_sha256'] != digest:
            raise ValueError('existing evidence hash does not match: ' + test['id'])
        suffix = path.suffix.lower()
        if not re.fullmatch(r'\.[a-z0-9]{1,10}', suffix):
            suffix = '.bin'
        name = f'evidence/{index:04d}{suffix}'
        test['evidence'] = name
        test['evidence_sha256'] = digest
        evidence.append((name, data))
    record_json = json.dumps(record, indent=2, allow_nan=False) + '\n'
    destination = Path(destination)
    destination.mkdir()
    (destination / 'evidence').mkdir()
    for name, data in evidence:
        path = destination / name
        path.write_bytes(data)
        if hashlib.sha256(path.read_bytes()).digest() != hashlib.sha256(data).digest():
            raise OSError('evidence copy verification failed: ' + name)
    (destination / 'record.json').write_text(record_json, encoding='utf-8')
    return len(evidence)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('record', type=Path)
    parser.add_argument('--evidence-root', type=Path, required=True)
    parser.add_argument('destination', type=Path, help='new directory; never overwritten')
    args = parser.parse_args()
    try:
        count = package(args.record, args.evidence_root, args.destination)
    except (OSError, ValueError, RuntimeError) as exc:
        print('ERROR: ' + str(exc), file=sys.stderr)
        return 1
    print(f'Packaged {count} test evidence file(s); review and release are separate.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
