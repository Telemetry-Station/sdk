#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Package an F169 build for review; does not approve or program firmware."""
import argparse
import hashlib
import json
import sys
from pathlib import Path

import build_f169
from production_record import nonempty_string, parse_json


SCOPE = 'compile/link only; bench example, not production release'


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def memory_report(manifest):
    memory = manifest.get('memory')
    stack = manifest.get('stack_static')
    reserved = manifest.get('stack_reserved')
    if not isinstance(memory, dict) or not isinstance(stack, dict):
        raise ValueError('missing memory or stack report')
    if type(reserved) is not int or reserved != build_f169.STACK_RESERVED:
        raise ValueError('invalid stack reservation')
    regions = {}
    for name in ('RAM', 'FLASH'):
        region = memory.get(name)
        if not isinstance(region, dict):
            raise ValueError('missing ' + name + ' region')
        capacity, used, free = (region.get(key) for key in ('capacity', 'used', 'free'))
        if (any(type(value) is not int or value < 0 for value in (capacity, used, free))
                or not capacity or used + free != capacity):
            raise ValueError('invalid ' + name + ' budget')
        regions[name] = {'capacity': capacity, 'used': used, 'free': free}
    worst, headroom = stack.get('worst_case'), stack.get('headroom')
    if (type(worst) is not int or type(headroom) is not int or worst < 0
            or headroom < build_f169.STACK_MARGIN or worst + headroom != reserved):
        raise ValueError('invalid stack budget or insufficient headroom')
    return {'memory': regions, 'stack_reserved': reserved, 'stack_worst_case': worst,
            'stack_headroom': headroom, 'stack_high_water': 'NOT VERIFIED'}


def export(build_dir, review_path, destination):
    build_dir = Path(build_dir)
    review_bytes = Path(review_path).read_bytes()
    review = parse_json(review_bytes)
    manifest_bytes = (build_dir / 'build_manifest.json').read_bytes()
    manifest = parse_json(manifest_bytes)
    order_bytes = (build_dir / 'order.json').read_bytes()
    order = parse_json(order_bytes)
    image = (build_dir / 'firmware.out').read_bytes()
    if not isinstance(manifest, dict) or manifest.get('status') != 'PASS' or manifest.get('scope') != SCOPE:
        raise ValueError('not a passing F169 bench build manifest')
    if not isinstance(order, dict):
        raise ValueError('order must be an object')
    build_f169.validate(order)
    image_hash, order_hash = sha256(image), sha256(order_bytes)
    if not image or manifest.get('image_sha256') != image_hash:
        raise ValueError('image hash mismatch')
    if manifest.get('order_sha256') != order_hash or manifest.get('order') != order:
        raise ValueError('frozen order mismatch')
    if (not isinstance(review, dict)
            or set(review) != {'disposition', 'reviewer', 'reference', 'order_sha256', 'image_sha256'}
            or review.get('disposition') != 'CANDIDATE'
            or not nonempty_string(review.get('reviewer'))
            or not nonempty_string(review.get('reference'))
            or review.get('order_sha256') != order_hash
            or review.get('image_sha256') != image_hash):
        raise ValueError('review declaration must identify this order and image as a candidate')
    report = memory_report(manifest)
    files = {'firmware.out': image, 'order.json': order_bytes,
             'build_manifest.json': manifest_bytes, 'review.json': review_bytes}
    package = {'schema': 1, 'scope': 'Review candidate only; not release approval or flash verification',
               'order_id': order['order_id'], 'image_sha256': image_hash,
               'files_sha256': {name: sha256(data) for name, data in files.items()},
               'memory_report': report}
    destination = Path(destination)
    destination.mkdir()
    for name, data in files.items():
        path = destination / name
        path.write_bytes(data)
        if sha256(path.read_bytes()) != package['files_sha256'][name]:
            raise OSError('package verification failed: ' + name)
    (destination / 'candidate_manifest.json').write_text(json.dumps(package, indent=2) + '\n', encoding='utf-8')
    return package


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build_dir', type=Path)
    parser.add_argument('review', type=Path, help='review declaration JSON bound to the image and order')
    parser.add_argument('destination', type=Path, help='new directory; never overwritten')
    args = parser.parse_args()
    try:
        result = export(args.build_dir, args.review, args.destination)
    except (OSError, ValueError, RuntimeError) as exc:
        print('ERROR: ' + str(exc), file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
