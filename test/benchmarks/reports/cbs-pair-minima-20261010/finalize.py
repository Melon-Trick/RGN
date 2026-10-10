import hashlib
import json
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
DEST = ROOT / 'test/benchmarks/reports/cbs-pair-minima-20261010'
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from crowd_audit import audit


def load(path):
    return json.loads(path.read_text(encoding='utf-8'))


def stable(value):
    if isinstance(value, dict):
        return {k: stable(v) for k, v in value.items() if not k.endswith(('_ms', '_ns'))}
    if isinstance(value, list):
        return [stable(v) for v in value]
    return value


assert load(OUT / 'variants/receipt.json')['passed']
assert load(OUT / 'first/receipt.json')['passed']
rows = load(OUT / 'variants/measurements.json') + load(OUT / 'first/measurements.json')
(OUT / 'measurements.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
assert len(rows) == 6
assert len({(r['name'], r['mode']) for r in rows}) == 6
assert load(OUT / 'observer-receipt.json')['passed']
assert load(OUT / 'observer-receipt.json')['mutation_refused']
assert load(OUT / 'floor-red-green.json')['passed']
regression = load(OUT / 'stronger-floor/regression.json')
assert regression['passed'] and regression['cases'] == 3456
assert not regression['changes'] and not regression['failures']
assert 'categories=4 cases=7' in (OUT / 'sanitizers/observer-run.log').read_text()
assert 'joint_oracle_cases=8736' in (OUT / 'sanitizers/floor-run.log').read_text()
candidate_rows = []
raw_files = []
for row in rows:
    folder = row['name'] + '-' + row['mode']
    baseline_root = OUT / ('first' if row['name'] == 'catalog-24-volume-True' else 'variants') / folder
    reference = load(baseline_root / 'reference/report.json')
    observer = load(baseline_root / 'observer/report.json')
    trial_root = OUT / 'stronger-floor/maps' / folder
    candidate = load(trial_root / 'report.json')
    assert stable(reference) == stable(observer) == stable(candidate), folder
    scene = load(baseline_root / 'reference/scene.json')
    assert scene == load(baseline_root / 'observer/scene.json') == load(trial_root / 'scene.json')
    safety = audit(reference, scene)
    assert safety['safety_passed'], (folder, safety)
    arrivals = sum(a['arrival_s'] is not None for a in reference['agents'])
    assert arrivals == (0 if row['mode'] == 'exact' else 24)
    if row['mode'] == 'bounded_arrival':
        import math
        for assignment in reference['formation']['assignments']:
            endpoint = reference['agents'][assignment['agent'] - 1]['trail'][-1]
            assert math.dist(endpoint, assignment['position']) <= .25
    profile_log = (trial_root / 'run.log').read_text(encoding='utf-8')
    assert 'RGN_CBS_MINIMUM_MISMATCH' not in profile_log
    profiles = [json.loads(line.removeprefix('RGN_CBS_MINIMUM_PROFILE'))
                for line in profile_log.splitlines() if line.startswith('RGN_CBS_MINIMUM_PROFILE')]
    assert [p['work'] for p in profiles] == [p['work'] for p in row['observations']], folder
    event_deltas = [[b - a for a, b in zip(before['events'][phase], after['events'][phase], strict=True)]
                    for before, after in zip(row['observations'], profiles, strict=True)
                    for phase in range(3)]
    candidate_rows.append({'name': row['name'], 'mode': row['mode'], 'arrivals': arrivals,
                           'functional_equal': True, 'exclusive_work_equal': True,
                           'catalog': row['catalog'], 'configuration': row['configuration'],
                           'safety': safety, 'event_deltas': event_deltas,
                           'measured_work_or_memory_gain': False})
    for role, source in [('reference', baseline_root / 'reference'),
                         ('observer', baseline_root / 'observer'), ('stronger_floor', trial_root)]:
        for filename in ('scene.json', 'report.json', 'run.log', 'exit.json'):
            path = source / filename
            if path.exists():
                raw_files.append((path, folder + '/' + role + '/' + filename))

DEST.mkdir(parents=True, exist_ok=True)
manifest = []
with zipfile.ZipFile(DEST / 'native-reports.zip', 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
    for path, name in raw_files:
        payload = path.read_bytes()
        archive.writestr(name, payload)
        manifest.append({'path': name, 'bytes': len(payload),
                         'sha256': hashlib.sha256(payload).hexdigest()})
(DEST / 'native-manifest.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
(DEST / 'candidate-measurements.json').write_text(json.dumps(candidate_rows, indent=2), encoding='utf-8')
for filename in ('measurements.json', 'inputs.json', 'archive-identity.json', 'observer-receipt.json',
                 'observer-compile.log', 'observer-run.log', 'observer-mutation.log',
                 'floor-red-green.json', 'reference-floor-build.log', 'reference-floor-run.log',
                 'candidate-floor-build.log', 'candidate-floor-run.log'):
    shutil.copyfile(OUT / filename, DEST / filename)
if (OUT / 'initial-replay-error.json').exists():
    shutil.copyfile(OUT / 'initial-replay-error.json', DEST / 'initial-replay-error.json')
if (OUT / 'pair-work.png').exists():
    shutil.copyfile(OUT / 'pair-work.png', DEST / 'pair-work.png')
for filename in ('probe.h', 'observer_tests.cpp', 'stronger_floor_tests.cpp'):
    shutil.copyfile(OUT / filename, DEST / (filename + '.txt'))
for filename in ('build_probe.py', 'validate_observer.py', 'verify_archives.py', 'replay.py',
                 'build_floor_probe.py', 'try_stronger_floor.py', 'validate_floor.py',
                 'replay_floor.py', 'sanitize.sh', 'finalize.py'):
    shutil.copyfile(OUT / filename, DEST / filename)
shutil.copytree(OUT / 'sanitizers', DEST / 'sanitizers', dirs_exist_ok=True)
private = DEST / 'stronger-floor'; private.mkdir(exist_ok=True)
for filename in ('regression.json', 'studio-inputs.json', 'reference.csv', 'candidate.csv'):
    shutil.copyfile(OUT / 'stronger-floor' / filename, private / filename)
if (OUT / 'stronger-floor/initial-compile.log').exists():
    shutil.copyfile(OUT / 'stronger-floor/initial-compile.log', private / 'initial-compile.log')
for filename in ('earliest_fixed_pair_admission.h', 'nearest_radial_pair_escape.h'):
    shutil.copyfile(OUT / 'stronger-floor/include/rgn/motion/control/cbs/pairs' / filename,
                    private / (filename + '.txt'))
receipt = {'passed': True, 'reference_head': load(OUT / 'inputs.json')['head'],
           'categories': 5, 'observer_guards': {'cases': 7, 'categories': 4, 'mutation_refused': True},
           'current_exact_bounded': {'report_pairs': 6, 'functional_equal': True,
                                    'bounded_arrivals': 72, 'exact_budget_refusals': 3},
           'private_floor_oracle': {'retained_floor_cases': 12, 'joint_cutoff_cases': 8736,
                                   'reference_red_candidate_green': True},
           'historical_composition': {'cases': 3456, 'all_csv_fields_equal': True},
           'private_large_candidate': {'cases': 6, 'all_non_time_report_fields_equal': True,
                                       'exclusive_work_equal': True, 'measured_gain': False},
           'targeted_sanitizers': {'observer': True, 'private_floor': True},
           'production_changed': False, 'CPU_qualification': False, 'universal_progress': False,
           'candidate_selected': False}
(DEST / 'receipt.json').write_text(json.dumps(receipt, indent=2), encoding='utf-8')
print('Retained five categories; private candidate not selected: no measured gain in six large cases')
