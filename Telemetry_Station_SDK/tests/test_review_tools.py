#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Host-only checks of build candidate and unit evidence packaging."""
import copy
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import export_f169
import package_evidence
import production_record


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8')


class ReviewToolsTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.build = self.root / 'build'
        self.build.mkdir()
        self.order = json.loads((ROOT / 'orders/bench.json').read_text())
        write_json(self.build / 'order.json', self.order)
        (self.build / 'firmware.out').write_bytes(b'synthetic image')
        self.image_hash = export_f169.sha256((self.build / 'firmware.out').read_bytes())
        self.order_hash = export_f169.sha256((self.build / 'order.json').read_bytes())
        self.manifest = {
            'status': 'PASS', 'scope': export_f169.SCOPE, 'order': self.order,
            'order_sha256': self.order_hash, 'image_sha256': self.image_hash,
            'memory': {'RAM': {'capacity': 2048, 'used': 1024, 'free': 1024},
                       'FLASH': {'capacity': 32768, 'used': 16000, 'free': 16768}},
            'stack_reserved': 512, 'stack_static': {'worst_case': 384, 'headroom': 128},
        }
        write_json(self.build / 'build_manifest.json', self.manifest)
        self.review = {'disposition': 'CANDIDATE', 'reviewer': 'example',
                       'reference': 'example-review', 'order_sha256': self.order_hash,
                       'image_sha256': self.image_hash}
        self.review_path = self.root / 'review.json'
        write_json(self.review_path, self.review)

    def test_candidate_package_and_collision(self):
        destination = self.root / 'candidate'
        result = export_f169.export(self.build, self.review_path, destination)
        self.assertEqual(result['image_sha256'], self.image_hash)
        self.assertEqual(result['memory_report']['stack_headroom'], 128)
        self.assertEqual(result['memory_report']['stack_high_water'], 'NOT VERIFIED')
        self.assertEqual(result, json.loads((destination / 'candidate_manifest.json').read_text()))
        for name, digest in result['files_sha256'].items():
            self.assertEqual(hashlib.sha256((destination / name).read_bytes()).hexdigest(), digest)
        with self.assertRaises(FileExistsError):
            export_f169.export(self.build, self.review_path, destination)
        self.assertEqual((destination / 'firmware.out').read_bytes(), b'synthetic image')

    def test_candidate_rejects_mismatches(self):
        for key, value in [('image_sha256', '0' * 64), ('order_sha256', '0' * 64),
                           ('reviewer', ''), ('disposition', 'APPROVED')]:
            with self.subTest(key=key):
                bad = dict(self.review, **{key: value})
                write_json(self.review_path, bad)
                with self.assertRaises(ValueError):
                    export_f169.export(self.build, self.review_path, self.root / 'candidate')
        write_json(self.review_path, self.review)
        for key, value in [('image_sha256', '0' * 64), ('order_sha256', '0' * 64),
                           ('status', 'FAIL'), ('scope', 'production')]:
            with self.subTest(manifest=key):
                write_json(self.build / 'build_manifest.json', dict(self.manifest, **{key: value}))
                with self.assertRaises(ValueError):
                    export_f169.export(self.build, self.review_path, self.root / 'candidate')
        write_json(self.build / 'build_manifest.json', self.manifest)
        (self.build / 'firmware.out').write_bytes(b'changed')
        with self.assertRaises(ValueError):
            export_f169.export(self.build, self.review_path, self.root / 'candidate')
        self.assertFalse((self.root / 'candidate').exists())

    def test_budget_boundaries(self):
        for headroom, accepted in [(64, True), (63, False)]:
            manifest = copy.deepcopy(self.manifest)
            manifest['stack_static'] = {'worst_case': 512 - headroom, 'headroom': headroom}
            if accepted:
                self.assertEqual(export_f169.memory_report(manifest)['stack_headroom'], headroom)
            else:
                with self.assertRaises(ValueError):
                    export_f169.memory_report(manifest)
        bad = copy.deepcopy(self.manifest)
        bad['memory']['RAM']['free'] = 1
        with self.assertRaises(ValueError):
            export_f169.memory_report(bad)
        result = subprocess.run([sys.executable, str(ROOT / 'tools/memory_budget.py'),
                                 str(self.build / 'build_manifest.json')], text=True, capture_output=True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(json.loads(result.stdout)['stack_headroom'], 128)
        write_json(self.build / 'build_manifest.json', bad)
        result = subprocess.run([sys.executable, str(ROOT / 'tools/memory_budget.py'),
                                 str(self.build / 'build_manifest.json')], text=True, capture_output=True)
        self.assertEqual(result.returncode, 1)
        self.assertIn('ERROR:', result.stderr)

    def test_evidence_packaging_and_checker(self):
        evidence = self.root / 'original'
        evidence.mkdir()
        (evidence / 'measurement.txt').write_text('synthetic measurement')
        record = {key: 'example' for key in ('board_serial', 'board_revision', 'station_id',
                                              'operator', 'timestamp_utc')}
        record.update(verified_image_sha256=self.image_hash, final_state='off',
                      tests=[{'id': 'rail', 'status': 'PASS', 'value': 4, 'unit': 'V',
                              'evidence': 'measurement.txt'}])
        record_path = self.root / 'input.json'
        write_json(record_path, record)
        destination = self.root / 'run'
        self.assertEqual(package_evidence.package(record_path, evidence, destination), 1)
        packaged = production_record.read_json(destination / 'record.json')
        self.assertEqual(packaged['tests'][0]['evidence'], 'evidence/0001.txt')
        policy = {'approved_by': 'example', 'approval_id': 'example', 'image_sha256': self.image_hash,
                  'required_final_state': 'off',
                  'required_tests': [{'id': 'rail', 'minimum': 3, 'maximum': 5, 'unit': 'V'}]}
        self.assertEqual(production_record.evaluate(policy, packaged, destination)['decision'], 'RECORD_ACCEPTED')
        self.assertEqual(production_record.read_json(record_path), record)
        with self.assertRaises(FileExistsError):
            package_evidence.package(record_path, evidence, destination)
        (destination / packaged['tests'][0]['evidence']).write_text('changed')
        self.assertEqual(production_record.evaluate(policy, packaged, destination)['decision'], 'HOLD')

    def test_evidence_rejects_invalid_and_preserves_failure(self):
        root = self.root / 'evidence-root'
        root.mkdir()
        (root / 'log').write_text('synthetic failure')
        (self.root / 'outside').write_text('outside')
        (root / 'link').symlink_to(self.root / 'outside')
        record_path = self.root / 'record.json'
        for test in [{'id': 'x', 'status': 'FAIL', 'evidence': '../outside'},
                     {'id': 'x', 'status': 'FAIL', 'evidence': 'link'},
                     {'id': 'x', 'status': 'FAIL', 'evidence': 'log', 'evidence_sha256': 'wrong'},
                     {'id': '', 'status': 'FAIL', 'evidence': 'log'}]:
            write_json(record_path, {'tests': [test]})
            with self.assertRaises(ValueError):
                package_evidence.package(record_path, root, self.root / 'run')
        write_json(record_path, {'tests': [{'id': 'x', 'status': 'FAIL', 'evidence': 'log'}]})
        package_evidence.package(record_path, root, self.root / 'run')
        self.assertEqual(production_record.read_json(self.root / 'run/record.json')['tests'][0]['status'], 'FAIL')

    def test_command_line_errors(self):
        for script, args in [('export_f169.py', [str(self.build), str(self.review_path), str(self.root / 'out')]),
                             ('package_evidence.py', [str(self.root / 'missing'), '--evidence-root',
                                                      str(self.root), str(self.root / 'run')])]:
            if script == 'export_f169.py':
                write_json(self.review_path, dict(self.review, image_sha256='0' * 64))
            result = subprocess.run([sys.executable, str(ROOT / 'tools' / script), *args],
                                    text=True, capture_output=True)
            self.assertEqual(result.returncode, 1)
            self.assertIn('ERROR:', result.stderr)

    def test_command_line_success(self):
        destination = self.root / 'candidate'
        result = subprocess.run([sys.executable, str(ROOT / 'tools/export_f169.py'),
                                 str(self.build), str(self.review_path), str(destination)],
                                text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout)['image_sha256'], self.image_hash)
        root = self.root / 'original'
        root.mkdir()
        (root / 'snapshot.json').write_text('{"synthetic": true}\n')
        record_path = self.root / 'record.json'
        write_json(record_path, {'tests': [{'id': 'snapshot', 'status': 'NOT RUN',
                                           'evidence': 'snapshot.json'}]})
        run = self.root / 'run'
        result = subprocess.run([sys.executable, str(ROOT / 'tools/package_evidence.py'),
                                 str(record_path), '--evidence-root', str(root), str(run)],
                                text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        result_record = production_record.read_json(run / 'record.json')
        self.assertEqual(result_record['tests'][0]['status'], 'NOT RUN')
        self.assertEqual(result_record['tests'][0]['evidence'], 'evidence/0001.json')


if __name__ == '__main__':
    unittest.main()
