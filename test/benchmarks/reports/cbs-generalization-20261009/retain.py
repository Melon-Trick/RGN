import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
REPORT = ROOT / 'test/benchmarks/reports/cbs-generalization-20261009'
scopes = {}
for name, count in (('cbs-scale', 22), ('cbs-complement', 7), ('cbs-generalization', 8)):
    receipts = list((OUT / name).glob('*/regression.json'))
    assert len(receipts) == 1, receipts
    receipt = json.loads(receipts[0].read_text(encoding='utf-8'))
    assert receipt['passed'] and receipt['tests'] == count, receipt
    scopes[name] = receipts[0].parent
historical = list((OUT / 'cbs-bounded-maps').glob('*/regression.json'))
assert len(historical) == 1
failure = json.loads(historical[0].read_text(encoding='utf-8'))
assert not failure['passed']
assert '***Timeout 240.' in (historical[0].parent / 'tests.log').read_text(encoding='utf-8')
scopes['cbs-bounded-maps-initial'] = historical[0].parent
isolated = list((OUT / 'cbs-historical-volume').glob('*/regression.json'))
assert len(isolated) == 1
assert not json.loads(isolated[0].read_text(encoding='utf-8'))['passed']
assert '***Timeout 240.' in (isolated[0].parent / 'tests.log').read_text(encoding='utf-8')
scopes['cbs-historical-volume'] = isolated[0].parent
identity = json.loads((OUT / 'binary-identity.json').read_text(encoding='utf-8'))
assert identity['passed'] and identity['before'] == identity['after']
old = json.loads((ROOT / 'test/benchmarks/reports/cbs-ees-removal-20261009/source-fingerprints.json').read_text(encoding='utf-8'))
for name, digest in identity['after'].items():
    assert old['build/Windows/editor/' + name] == digest
REPORT.mkdir(parents=True, exist_ok=True)
for name, source in scopes.items():
    destination = REPORT / name
    destination.mkdir(exist_ok=True)
    for file in ('regression.json', 'build.log', 'tests.log', 'tests.xml'):
        shutil.copy2(source / file, destination / file)
for file in ('cache-probe-receipt.json', 'current.log', 'current-build.log',
             'warm-zero-mutant.log', 'warm-zero-mutant-build.log', 'cache_probe.cpp',
             'cache_probe.py', 'feedback.py', 'feedback-policy.json', 'audit.py',
             'replay.py', 'render.py', 'sanitize.sh', 'binary-identity.json',
             'paired-modes.json', 'exploration-receipt.json', 'mode-work.png',
             'catalog.py', 'catalog-preservation.json', 'policy-check.log', 'README.md',
             'tracking.py', 'retain.py', 'identity.py'):
    shutil.copy2(OUT / file, REPORT / file)
shutil.copytree(OUT / 'sanitizers', REPORT / 'sanitizers', dirs_exist_ok=True)
shutil.copy2(OUT / 'maps/summary.json', REPORT / 'exploration.json')
shutil.copy2(OUT / 'launch-failure/summary.json', REPORT / 'launch-failure.json')

maps = []
for scope, native_prefix in (('cbs-generalization', 'cbs-generalization-'),
                             ('cbs-bounded-maps', 'cbs-bounded-maps-')):
    for case in (ROOT / 'build/Windows/editor/tools/editor').glob(native_prefix + '*'):
        receipts = sorted(case.glob('run-*/summary.json'), key=lambda path: path.stat().st_mtime)
        assert receipts, case
        rows = json.loads(receipts[-1].read_text(encoding='utf-8'))
        assert all(row['passed'] for row in rows), rows
        maps.extend({'scope': scope, **row} for row in rows)
        for child in receipts[-1].parent.iterdir():
            if not child.is_dir():
                continue
            destination = REPORT / 'scenes' / case.name / child.name
            destination.mkdir(parents=True, exist_ok=True)
            shutil.copy2(child / 'scene.json', destination / 'scene.json')
            shutil.copy2(child / 'run.log', destination / 'run.log')
late = list((OUT / 'historical-shaft-return').glob('run-*/summary.json'))
assert len(late) == 1
late_rows = json.loads(late[0].read_text(encoding='utf-8'))
assert len(late_rows) == 1 and late_rows[0]['passed']
maps.extend({'scope': 'cbs-bounded-maps', 'isolated_case': True, **row} for row in late_rows)
for child in late[0].parent.iterdir():
    if child.is_dir():
        destination = REPORT / 'scenes/historical-shaft-return' / child.name
        destination.mkdir(parents=True, exist_ok=True)
        shutil.copy2(child / 'scene.json', destination / 'scene.json')
        shutil.copy2(child / 'run.log', destination / 'run.log')
        native = REPORT / 'native-reports'
        native.mkdir(exist_ok=True)
        shutil.copy2(child / 'report.json', native / 'historical-shaft-return.json')
assert len([row for row in maps if row['scope'] == 'cbs-generalization']) == 28
assert len([row for row in maps if row['scope'] == 'cbs-bounded-maps']) == 12
(REPORT / 'maps.json').write_text(json.dumps(maps, indent=2), encoding='utf-8')

# New registered arrivals must reproduce every explored catalog field. Neither
# timing nor whole-process RAM is qualified by these native work comparisons.
baseline = json.loads((OUT / 'maps/summary.json').read_text(encoding='utf-8'))
equal_fields = 0
for case in (REPORT / 'scenes').glob('cbs-generalization-*'):
    if case.name.endswith('refusals'):
        continue
    for child in case.iterdir():
        scene = json.loads((child / 'scene.json').read_text(encoding='utf-8'))
        originals = []
        for row in baseline:
            if not row['passed']:
                continue
            original = json.loads((OUT / 'maps' / row['name'] / 'scene.json').read_text(encoding='utf-8'))
            if original == scene:
                originals.append(row)
        assert len(originals) == 1, child
        measured = next(row for row in maps if row.get('name') == child.name
                        and row['scope'] == 'cbs-generalization'
                        and row.get('catalog') == originals[0]['catalog'])
        assert measured['arrived'] == 3
        equal_fields += len(measured['catalog'])
assert equal_fields == 240, equal_fields
old_maps = json.loads((ROOT / 'test/benchmarks/reports/cbs-ees-removal-20261009/maps-measurements.json').read_text(encoding='utf-8'))
old_rows = {row['name']: row for group in old_maps for row in group['summary']}
historical_fields = 0
for row in maps:
    if row['scope'] == 'cbs-bounded-maps':
        old_row = old_rows[row['name']]
        assert row['source_sha256'] == old_row['source_sha256']
        assert row['catalog'] == old_row['catalog'], row['name']
        historical_fields += len(row['catalog'])
assert historical_fields == 120

for name in ('slalom-gates-bounded_arrival-0-False', 'flight-asteroids-bounded_arrival-0-False',
             'city-blocks-exact-0-False'):
    destination = REPORT / 'native-reports'
    destination.mkdir(exist_ok=True)
    shutil.copy2(OUT / 'maps' / name / 'report.json', destination / (name + '.json'))
changed = subprocess.check_output(['git', 'diff', '--name-only'], cwd=ROOT, text=True).splitlines()
changed += ['tools/editor/tests/coordination_map_refusals.py']
fingerprints = {name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest()
                for name in changed if (ROOT / name).exists()}
(REPORT / 'source-fingerprints.json').write_text(json.dumps(fingerprints, indent=2), encoding='utf-8')
(REPORT / 'receipt.json').write_text(json.dumps({
    'reference': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
    'new_guard_scope_passed': True, 'scopes': {name: json.loads((path / 'regression.json').read_text(encoding='utf-8')).get('tests')
                              for name, path in scopes.items()},
    'initial_historical_scope_passed': False, 'historical_ground_passed': True,
    'isolated_historical_volume_passed': False, 'isolated_shaft_return_passed': True,
    'historical_timing_gate_passed': False,
    'new_arrival_scenes': 24, 'new_arrived_agents': 72, 'infeasible_formation_refusals': 4,
    'historical_arrival_scenes': 12, 'historical_arrived_agents': 36,
    'new_catalog_fields_equal_on_registered_replay': equal_fields,
    'historical_catalog_fields_equal': historical_fields,
    'pair_cache_admissions': 160, 'cache_recovery_sequences': 12,
    'production_binary_identity': True, 'performance_gate': False}, indent=2), encoding='utf-8')
print('Retained report:', REPORT)
