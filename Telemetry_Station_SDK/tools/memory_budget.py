#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Summarize the memory and static stack budget from an F169 build manifest."""
import argparse
import json
import sys
from pathlib import Path

from export_f169 import SCOPE, memory_report
from production_record import read_json


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path)
    args = parser.parse_args()
    try:
        manifest = read_json(args.manifest)
        if not isinstance(manifest, dict) or manifest.get('status') != 'PASS' or manifest.get('scope') != SCOPE:
            raise ValueError('not a passing F169 bench build manifest')
        report = memory_report(manifest)
    except (OSError, ValueError, RuntimeError) as exc:
        print('ERROR: ' + str(exc), file=sys.stderr)
        return 1
    print(json.dumps(report, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
