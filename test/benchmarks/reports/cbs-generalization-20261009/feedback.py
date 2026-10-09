import hashlib
import json
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
policy = json.loads((ROOT / 'tools/test/development.json').read_text(encoding='utf-8'))
policy['scopes']['cbs-complement'] = {
    'targets': ['rgn.cbs-bounded-optimality', 'rgn.editor-cbs-bounded-tests',
                'rgn.editor-cbs-reservation-tests', 'rgn.cbs-catalog-engine', 'rgn.cbs-occupancy'],
    'tests': ['cbs-bounded-optimality', 'cbs-bounded-optimality.1.25',
              'cbs-bounded-optimality.2', 'editor-cbs-bounded',
              'editor-cbs-reservations', 'cbs-catalog-engine', 'cbs-occupancy'],
    'java': False, 'python': False}
policy['scopes']['cbs-historical-volume'] = {
    'targets': ['rgn.editor-report'], 'tests': ['editor-cbs-bounded-maps-volume'],
    'java': False, 'python': False}
(OUT / 'feedback-policy.json').write_text(json.dumps(policy, indent=2), encoding='utf-8')
artifacts = ['native/librgn_native.a', 'native/librgn_c.dll',
             'tools/editor/rgn.editor-report.exe']
build = ROOT / 'build/Windows/editor'
before = {name: hashlib.sha256((build / name).read_bytes()).hexdigest() for name in artifacts}
scopes = ['cbs-scale', 'cbs-complement', 'cbs-generalization', 'cbs-bounded-maps']
for scope in scopes:
    command = [sys.executable, '-X', 'utf8', str(ROOT / 'tools/test/development.py'),
               '--scope', scope, '--policy', str(OUT / 'feedback-policy.json'),
               '--build', str(build), '--jobs', '2', '--configuration', 'Release',
               '--cmake', 'C:/Program Files/CMake/bin/cmake.exe',
               '--ctest', 'C:/Program Files/CMake/bin/ctest.exe', '--output', str(OUT / scope)]
    result = subprocess.run(command, cwd=ROOT)
    if result.returncode != 0:
        assert scope == 'cbs-bounded-maps', scope
        receipts = list((OUT / scope).glob('*/tests.xml'))
        assert len(receipts) == 1
        cases = list(ET.parse(receipts[0]).getroot().iter('testcase'))
        failed = [case for case in cases if case.find('failure') is not None]
        assert len(failed) == 1 and failed[0].attrib['name'] == 'rgn.editor-cbs-bounded-maps-volume'
        assert 'Timeout' in (receipts[0].parent / 'tests.log').read_text(encoding='utf-8')
        scopes.append('cbs-historical-volume')
after = {name: hashlib.sha256((build / name).read_bytes()).hexdigest() for name in artifacts}
assert before == after, (before, after)
(OUT / 'binary-identity.json').write_text(json.dumps({'before': before, 'after': after,
                                                    'passed': True}, indent=2), encoding='utf-8')
