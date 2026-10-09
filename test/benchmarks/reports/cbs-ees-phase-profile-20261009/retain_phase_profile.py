from pathlib import Path
import hashlib
import json
import re
import shutil
import sys

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009'
report = root / 'test/benchmarks/reports/cbs-ees-phase-profile-20261009'
report.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(root / 'tools/test'))
from regression.core import compare_metrics

previous = root / 'test/benchmarks/reports/cbs-closed-departure-20261009'
bound_profiles = json.loads((root / 'test/benchmarks/reports/cbs-ees-bound-profile-20261009/measurements.json').read_text())
cases = []
for phase, mode in (('phases-ees', 'ees'), ('phases-bounded-ready', 'bounded')):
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
        original = (folder / row['name'] / 'run.log').read_text(encoding='utf-8')
        assert 'MISMATCH' not in original
        # The two Windows output streams share a redirected file. Retain raw
        # bytes; remove only the report CLI's exact status line, which can be
        # flushed in the middle of the diagnostic's large JSON line.
        log, markers = re.subn(r'(?:failed|succeeded); physics=(?:not_simulated|motion_models_only)\n', '', original)
        assert markers == 1
        values = [json.loads(line.removeprefix('RGN_CBS_PHASE_PROFILE')) for line in log.splitlines()
                  if line.startswith('RGN_CBS_PHASE_PROFILE')]
        measured = [v for v in values if v['expansions']]
        assert len(measured) == 1
        value = measured[0]
        reference = next(r['measured'] for r in bound_profiles if r['mode']==mode and r['name']==row['name'])
        assert sum(value['work']) == row['catalog']['expansions']
        assert value['work'][2] == reference['bound_charges']
        e = value['expansions']
        assert len(e) == reference['popped_calls']
        completed = [x for x in e if x['complete']]
        assert len(completed) == len(e) - (0 if row['passed'] else 1)
        successful_children = sum(x['children'] for x in e)
        assert successful_children + 1 == reference['admitted_calls']
        non_goal = e[:-1] if row['passed'] else e
        dead = [x for x in non_goal if x['complete'] and x['children']==0]
        summary = {'popped':len(e), 'complete_without_child':len(dead),
                   'without_child_work':sum(x['work'] for x in dead),
                   'selected_families':{str(i):sum(x['family']==i for x in e) for i in (0,1,2,3)},
                   'completed':len(completed), 'successful_children':successful_children,
                   'goal_excluded_from_without_child':row['passed'], 'stdout_markers_removed':markers}
        shutil.copy2(folder / row['name'] / 'run.log', target / (row['name'] + '.log'))
        cases.append({'mode':mode, 'name':row['name'], 'candidate':row, 'measured':value,
                      'summary':summary, 'catalog_metrics_exact':checked})
assert len(cases)==5
(report / 'measurements.json').write_text(json.dumps(cases,indent=2)+'\n')
for name in ('compile.log', 'link.log', 'inputs.json', 'navigation_cbs_reservations.cpp'):
    shutil.copy2(out / 'phase-profile-probe' / name, report / (name + ('.txt' if name.endswith('.cpp') else '')))
for path in (out / 'phase-profile-probe/include').rglob('*.h'):
    shutil.copy2(path, report / (path.name+'.txt'))
for name in ('compile.log', 'run.log', 'sanitizers.log', 'receipt.json', 'ledger.cpp'):
    shutil.copy2(out / 'phase-ledger' / name, report / ('ledger-'+name+('.txt' if name.endswith('.cpp') else '')))
for name in ('prepare_phase_probe.py','build_phase_probe.py','replay_probe.py','validate_phase_profile.py','retain_phase_profile.py'):
    shutil.copy2(out / name, report / name)
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((report / 'inputs.json').read_text())
assert inputs['baseline']['rgn.editor-report.exe']==digest(root / 'build/Windows/editor/tools/editor/rgn.editor-report.exe')
assert inputs['baseline']['librgn_native.a']==digest(root / 'build/Windows/editor/native/librgn_native.a')
assert json.loads((report/'ledger-receipt.json').read_text())['helper_sha256']==digest(out/'phase_profile.h')
receipt={'profiling_controls_passed':True,'exact_replays':5,'catalog_metrics_checked':50,
         'independent_ledger_cases':6,'production_changed':False,'CPU_qualification':False,
         'main_runner_sha256':inputs['baseline']['rgn.editor-report.exe'],
         'profile_runner_sha256':inputs['candidate_runner_sha256'],
         'diagnostic_sources_sha256':{p.name:digest(p) for p in sorted(report.glob('*.txt'))}}
(report/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
for r in cases: print(r['mode'],r['name'],r['measured']['work'],r['summary'])
