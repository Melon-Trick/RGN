from pathlib import Path
import hashlib
import json
import shutil
import sys

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009'
report = root / 'test/benchmarks/reports/cbs-ees-bound-profile-20261009'
report.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(root / 'tools/test'))
from regression.core import compare_metrics

previous = root / 'test/benchmarks/reports/cbs-closed-departure-20261009'
cases = []
for phase, mode in (('profile-ees-standard', 'ees'), ('profile-bounded-standard', 'bounded'),
                    ('profile-ees-variants', 'ees')):
    baseline = json.loads((previous / (mode + '-large/summary.json')).read_text())
    folder = out / phase
    target = report / phase
    target.mkdir(exist_ok=True)
    for name in ('summary.json', 'receipt.json'):
        shutil.copy2(folder / name, target / name)
    for row in json.loads((target / 'summary.json').read_text()):
        before = next(r for r in baseline if r['name'] == row['name'])
        assert row['caps'] == before['caps'] and row['source_sha256'] == before['source_sha256']
        assert row['passed'] == before['passed'] and row['safety_passed']
        checked = compare_metrics({k: str(v) for k,v in before['catalog'].items()},
                                  {k: str(v) for k,v in row['catalog'].items()},
                                  {'timing_pattern': '$^', 'resource_pattern': '$^'})
        log = (folder / row['name'] / 'run.log').read_text(encoding='utf-8')
        assert 'MISMATCH' not in log
        measurements = [json.loads(line.removeprefix('RGN_CBS_BOUND_PROFILE'))
                        for line in log.splitlines() if line.startswith('RGN_CBS_BOUND_PROFILE')]
        measured = [value for value in measurements if value['bound_calls']]
        assert len(measured) == 1
        value = measured[0]
        assert value['total_charges'] == row['catalog']['expansions']
        assert value['admitted_calls'] + value['enqueue_refused_calls'] == row['catalog']['admitted_nodes']
        assert value['admitted_calls'] == value['popped_calls'] + value['queued_calls']
        assert value['admitted_charges'] == value['popped_charges'] + value['queued_charges']
        assert value['bound_charges'] == value['admitted_charges'] + value['duplicate_charges'] + value['incomplete_charges']
        assert value['total_charges'] >= value['bound_charges']
        shutil.copy2(folder / row['name'] / 'run.log', target / (row['name'] + '.log'))
        cases.append({'mode': mode, 'name': row['name'], 'candidate': row,
                      'measured': value, 'catalog_metrics_exact': checked})
assert len(cases) == 5
(report / 'measurements.json').write_text(json.dumps(cases, indent=2) + '\n')
for name in ('compile.log', 'link.log', 'inputs.json', 'navigation_cbs_reservations.cpp'):
    shutil.copy2(out / 'bound-profile-probe' / name, report / (name + ('.txt' if name.endswith('.cpp') else '')))
for path in (out / 'bound-profile-probe/include').rglob('*.h'):
    shutil.copy2(path, report / (path.name + '.txt'))
for name in ('compile.log', 'run.log', 'sanitizers.log', 'receipt.json', 'ledger.cpp'):
    shutil.copy2(out / 'bound-ledger' / name, report / ('ledger-' + name + ('.txt' if name.endswith('.cpp') else '')))
for name in ('build_probe.py', 'replay_probe.py', 'validate_bound_profile.py', 'retain_bound_profile.py',
             'check_archives.py', 'archive-isolation.json'):
    shutil.copy2(out / name, report / name)
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
inputs = json.loads((report / 'inputs.json').read_text())
assert inputs['diagnostic_headers_sha256']['include\\rgn\\motion\\control\\cbs\\bound_profile.h'] == digest(out / 'bound_profile.h')
assert inputs['baseline']['rgn.editor-report.exe'] == digest(root / 'build/Windows/editor/tools/editor/rgn.editor-report.exe')
assert inputs['baseline']['librgn_native.a'] == digest(root / 'build/Windows/editor/native/librgn_native.a')
receipt = {'profiling_controls_passed': True, 'exact_replays': 5, 'catalog_metrics_checked': 50,
           'independent_ledger_cases': 6, 'production_changed': False, 'CPU_qualification': False,
           'main_runner_sha256': inputs['baseline']['rgn.editor-report.exe'],
           'profile_runner_sha256': inputs['candidate_runner_sha256'],
           'diagnostic_sources_sha256': {
               path.name: digest(path) for path in sorted(report.glob('*.txt'))}}
(report / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
for row in cases:
    m = row['measured']
    print(row['mode'], row['name'], 'popped', m['popped_calls'], 'queued', m['queued_calls'],
          'queued work', m['queued_charges'], 'share', 100*m['queued_charges']/m['total_charges'])
