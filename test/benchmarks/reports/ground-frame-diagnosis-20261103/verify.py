"""Authenticate this bounded diagnosis; do not imply global qualification."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
parser = argparse.ArgumentParser()
parser.add_argument('--current', action='store_true')
parser.add_argument('--audit', action='store_true')
args = parser.parse_args()
manifest = json.loads((HERE / 'manifest.json').read_text(encoding='utf-8'))
assert hashlib.sha256((HERE / 'evidence.zip').read_bytes()).hexdigest() == manifest['archive_sha256']
with zipfile.ZipFile(HERE / 'evidence.zip') as archive:
    assert sorted(archive.namelist()) == sorted(e['path'] for e in manifest['entries'])
    for entry in manifest['entries']:
        raw = archive.read(entry['path'])
        assert len(raw) == entry['bytes']
        assert hashlib.sha256(raw).hexdigest() == entry['sha256']

    def read(name):
        return json.loads(archive.read(name))

    windows = read('variants-windows/summary.json') + read('axes-windows/summary.json')
    linux = read('replay-linux/summary.json')
    expected = {'rotation-only': 869, 'translation-only': 468, 'half-turn-only': 869,
                'x-only': 470, 'y-only': 468, 'z-only': 470,
                'small-shift': 466, 'binary-shift': 470}
    assert len(windows) == len(linux) == 8
    for rows in (windows, linux):
        assert {r['case'] for r in rows} == set(expected)
        for row in rows:
            assert row['safety_passed'] and not row['errors']
            assert row['steps'] == expected[row['case']]
            success = row['case'] in ('rotation-only', 'half-turn-only')
            assert row['navigation'] == ('succeeded' if success else 'failed')
            assert row['arrived'] == (4 if success else 0)
    assert all(r['exact_behavior_except_cpu'] for r in linux)
    sys.path[:0] = [str(ROOT / 'modules/rgn-studio/tests'), str(ROOT / 'modules/rgn-studio')]
    from gui_parity import behavior
    for row in windows:
        folder = 'variants-windows' if row['case'] in ('rotation-only', 'translation-only', 'half-turn-only') else 'axes-windows'
        case = row['case'] + '/'
        left = read(folder + '/' + case + 'report.json')
        right = read('replay-linux/' + case + 'report.json')
        assert left['steps'] == row['steps'] and left['navigation'] == row['navigation']
        assert behavior(left) == behavior(right)
        assert archive.read(folder + '/' + case + 'scene.json') == archive.read('replay-linux/' + case + 'scene.json')
    for platform in ('windows', 'linux'):
        prefix = 'validation-final-' + platform + '/'
        paths = [n for n in archive.namelist() if n.startswith(prefix) and n.endswith('/regression.json')]
        assert len(paths) == 1
        regression = read(paths[0])
        assert regression['passed'] and regression['tests'] == 5
        xml = [n for n in archive.namelist() if n.startswith(prefix) and n.endswith('/tests.xml')]
        assert len(xml) == 1
        cases = ET.fromstring(archive.read(xml[0])).findall('.//testcase')
        assert len(cases) == 5 and all(c.find('failure') is None and c.find('error') is None for c in cases)
        assert {c.attrib['name'] for c in cases} == {'rgn.physical-avoidance', 'rgn.intent-forecast-replacement', 'rgn.stationary-ground-guidance', 'rgn.configuration-contract', 'rgn.numeric-default-baseline'}
        comparison = read('after-' + platform + '.json')
        production = [n for n in comparison['rebuilt'] if n.startswith('native/CMakeFiles/')]
        assert len(production) == 8 and set(production) <= set(comparison['identical'])
        before = {o['name']: o['sha256'] for o in read('before-' + platform + '.json')['objects']}
        after = {o['name']: o['sha256'] for o in comparison['objects']}
        assert all(before[n] == after[n] for n in production)
    analysis = read('origin-analysis.json')
    assert analysis['route_xy_exact'] and analysis['first_different_xy_step'] == 392
    for role in ('identity', 'translation'):
        assert read('trace-windows/' + role + '/identity.json')['exact_behavior_except_cpu']
        original = 'reference/population-4-counterflow/' if role == 'identity' else 'variants-windows/translation-only/'
        reference = behavior(read(original + 'report.json'))
        for prefix in ('trace-windows', 'restored-windows', 'validation-final-windows', 'validation-final-linux'):
            assert behavior(read(prefix + '/' + role + '/report.json')) == reference
    if args.current:
        current = ROOT / 'modules/rgn-engine/internal/rgn/motion/constraints/separation_rounding.h'
        assert current.read_bytes().replace(b'\r\n', b'\n') == archive.read('separation-after.h').replace(b'\r\n', b'\n')
        current = ROOT / 'modules/rgn-engine/src/motion/avoidance/intents/strategies/stopping_forecast.cpp'
        assert current.read_bytes().replace(b'\r\n', b'\n') == archive.read('reference-stopping_forecast.cpp').replace(b'\r\n', b'\n')
    if args.audit:
        assert (ROOT / 'modules/rgn-studio/tests/crowd_audit.py').read_bytes() == archive.read('audit-source/crowd_audit.py')
        from crowd_audit import audit
        count = 0
        for prefix, rows in (('variants-windows', windows[:3]), ('axes-windows', windows[3:]), ('replay-linux', linux)):
            for row in rows:
                base = prefix + '/' + row['case'] + '/'
                result = audit(read(base + 'report.json'), read(base + 'scene.json'))
                assert result['safety_passed'] and not result['errors'], (base, result)
                count += 1
        assert count == 16
print('Verified: bounded frame diagnosis;16 recorded safe audits;5 direct CTests/OS;8 unchanged SDK objects/OS.')
