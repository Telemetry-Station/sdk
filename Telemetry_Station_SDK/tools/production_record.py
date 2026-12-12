#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check release-record consistency, not measurements or release approval."""
import argparse
import hashlib
import json
import math
import re
import sys
from pathlib import Path


SCOPE = 'Evidence record consistency only; manufacturing release approval is separate'
SHA256 = re.compile(r'[0-9a-f]{64}')


def nonempty_string(value):
    return isinstance(value, str) and bool(value.strip())


def valid_id(value):
    return nonempty_string(value) and value == value.strip()


def finite_number(value):
    return type(value) is int or (type(value) is float and math.isfinite(value))


def evaluate(policy, record, root):
    reasons = []
    if not isinstance(policy, dict) or not isinstance(record, dict):
        return {'decision': 'HOLD', 'reasons': ['policy and record must be objects'], 'scope': SCOPE}

    for key in ('board_serial', 'board_revision', 'station_id', 'operator', 'timestamp_utc'):
        if not nonempty_string(record.get(key)):
            reasons.append('missing ' + key)
    if not all(nonempty_string(policy.get(key)) for key in ('approved_by', 'approval_id')):
        reasons.append('policy not approved')
    expected = policy.get('image_sha256')
    if (not isinstance(expected, str) or not SHA256.fullmatch(expected)
            or record.get('verified_image_sha256') != expected):
        reasons.append('image not independently verified')

    required = policy.get('required_tests')
    if not isinstance(required, list) or not required:
        reasons.append('empty or invalid required test plan')
        required = []
    tests = record.get('tests')
    if not isinstance(tests, list):
        reasons.append('invalid test results')
        tests = []

    specs = {}
    for spec in required:
        if not isinstance(spec, dict) or not valid_id(spec.get('id')):
            reasons.append('invalid required test id')
            continue
        test_id = spec['id']
        if test_id in specs:
            reasons.append('duplicate required test id: ' + test_id)
        specs[test_id] = spec
        if 'minimum' in spec or 'maximum' in spec:
            lo, hi = spec.get('minimum'), spec.get('maximum')
            if (not finite_number(lo) or not finite_number(hi) or lo > hi
                    or not nonempty_string(spec.get('unit'))):
                reasons.append(test_id + ' invalid policy limits/unit')

    results = {}
    for test in tests:
        if not isinstance(test, dict) or not valid_id(test.get('id')):
            reasons.append('invalid result test id')
            continue
        test_id = test['id']
        if test_id in results:
            reasons.append('duplicate test id: ' + test_id)
        results[test_id] = test

    root = Path(root).resolve()
    if not root.is_dir():
        reasons.append('evidence root is not a directory')
    for test_id, spec in specs.items():
        test = results.get(test_id)
        if test is None:
            reasons.append('missing ' + test_id)
            continue
        if test.get('status') != 'PASS':
            reasons.append(test_id + ' not PASS')
        if 'minimum' in spec or 'maximum' in spec:
            value, lo, hi = test.get('value'), spec.get('minimum'), spec.get('maximum')
            if (not finite_number(value) or not finite_number(lo) or not finite_number(hi)
                    or not lo <= value <= hi or test.get('unit') != spec.get('unit')):
                reasons.append(test_id + ' limits/unit invalid')
        try:
            evidence_path = test.get('evidence')
            digest = test.get('evidence_sha256')
            if not nonempty_string(evidence_path) or not isinstance(digest, str) or not SHA256.fullmatch(digest):
                raise ValueError('invalid evidence reference')
            evidence = (root / evidence_path).resolve()
            if not evidence.is_relative_to(root) or hashlib.sha256(evidence.read_bytes()).hexdigest() != digest:
                raise ValueError('evidence mismatch')
        except (OSError, ValueError, RuntimeError):
            reasons.append(test_id + ' evidence missing/mismatched')
    final_state = policy.get('required_final_state')
    if not nonempty_string(final_state) or record.get('final_state') != final_state:
        reasons.append('final state unverified')
    return {'decision': 'HOLD' if reasons else 'RECORD_ACCEPTED', 'reasons': reasons, 'scope': SCOPE}


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError('duplicate JSON key: ' + key)
        result[key] = value
    return result


def reject_constant(value):
    raise ValueError('invalid JSON constant: ' + value)


def parse_json(text):
    return json.loads(text, object_pairs_hook=unique_object,
                      parse_constant=reject_constant)


def read_json(path):
    return parse_json(path.read_text(encoding='utf-8'))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('policy', type=Path)
    parser.add_argument('record', type=Path)
    parser.add_argument('--evidence-root', type=Path, required=True)
    args = parser.parse_args()
    try:
        result = evaluate(read_json(args.policy), read_json(args.record), args.evidence_root)
    except (ValueError, OSError, RuntimeError) as exc:
        result = {'decision': 'HOLD', 'reasons': [str(exc)], 'scope': SCOPE}
    print(json.dumps(result, indent=2))
    return result['decision'] != 'RECORD_ACCEPTED'


if __name__ == '__main__':
    sys.exit(main())
