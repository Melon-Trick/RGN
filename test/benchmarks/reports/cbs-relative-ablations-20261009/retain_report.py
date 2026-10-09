from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess
import sys

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009'
report = root / 'test/benchmarks/reports/cbs-relative-ablations-20261009'
report.mkdir(parents=True, exist_ok=True)
reference_old = json.loads((report.parent / 'cbs-ees-20261009/large-summary.json').read_text())
reference_current = json.loads((report.parent / 'cbs-closed-departure-20261009/ees-large/summary.json').read_text())
experiments = {
    'unrefined': ('probe', ['unrefined-returns', 'unrefined-returns-variants'], reference_old),
    'unary': ('unary-probe', ['unary-returns'], reference_old),
    'canonical': ('canonical-probe', ['canonical-returns'], reference_old),
    'ees-ties': ('ees-ties-probe', ['ees-ties-standard'], reference_current),
    'model-probe': ('model-probe-probe', ['model-control', 'model-regularized'], reference_current),
}
checked, statistics, controls, rejected_controls = [], [], [], []
sys.path.insert(0, str(root / 'tools/test'))
from regression.core import compare_metrics

for name, (probe_name, campaigns, reference) in experiments.items():
    probe = out / probe_name
    target = report / name
    target.mkdir(exist_ok=True)
    shutil.copy2(probe / 'inputs.json', target / 'inputs.json')
    for filename in ('compile.log', 'link.log'):
        shutil.copy2(probe / filename, target / filename)
    for header in (probe / 'include').rglob('*.h'):
        shutil.copy2(header, target / 'private-header.h.txt')
    inputs = json.loads((target / 'inputs.json').read_text())
    rows = []
    for campaign in campaigns:
        folder = out / campaign
        dst = target / campaign
        dst.mkdir(exist_ok=True)
        for filename in ('summary.json', 'receipt.json'):
            shutil.copy2(folder / filename, dst / filename)
        receipt = json.loads((dst / 'receipt.json').read_text())
        assert receipt['binary_sha256'] == inputs['candidate_runner_sha256']
        for row in json.loads((dst / 'summary.json').read_text()):
            baseline = next(r for r in reference if r['name'] == row['name'])
            assert row['source_sha256'] == baseline['source_sha256']
            assert row['safety_passed'] and not row['errors']
            assert row['caps'] == baseline['caps']
            metrics = row['catalog']
            assert metrics['expansions'] <= row['caps']['maximum_expansions']
            assert metrics['admitted_nodes'] <= row['caps']['maximum_nodes']
            assert metrics['search_bytes'] <= row['caps']['maximum_bytes']
            if not row['passed']:
                assert metrics['status'] == 4 and metrics['selected_routes'] == [] and row['arrived'] == 0
            else:
                assert metrics['status'] == 0 and row['arrived'] == row['actors']
            if name == 'unrefined' or campaign == 'model-control':
                try:
                    comparison = compare_metrics(
                        {key: str(value) for key, value in baseline['catalog'].items()},
                        {key: str(value) for key, value in metrics.items()},
                        {'timing_pattern': '$^', 'resource_pattern': '$^'})
                except ValueError as failure:
                    if campaign == 'model-control':
                        raise
                    rejected_controls.append({'experiment': campaign, 'name': row['name'],
                                              'passed': False, 'error': str(failure),
                                              'baseline': baseline['catalog'], 'candidate': metrics})
                else:
                    controls.append({'experiment': campaign, 'name': row['name'],
                                     'catalog_values_checked': comparison})
                assert row['passed'] == baseline['passed']
            runlog = folder / row['name'] / 'run.log'
            logtarget = dst / (row['name'] + '.log')
            shutil.copy2(runlog, logtarget)
            for line in runlog.read_text(encoding='utf-8').splitlines():
                if line.startswith('rgn_ees_model '):
                    parsed = dict(re.findall(r'(\w+)=([^ ]+)', line))
                    if int(parsed['samples']):
                        statistics.append({'campaign': campaign, 'name': row['name'], **parsed})
            rows.append(row)
    checked.append({'experiment': name, 'cases': len(rows), 'arrivals': sum(r['passed'] for r in rows),
                    'safe_cases': len(rows), 'production_integrated': False,
                    'baseline_runner_sha256': inputs['baseline']['rgn.editor-report.exe'],
                    'candidate_runner_sha256': inputs['candidate_runner_sha256']})

assert len(controls) == 4
assert len(rejected_controls) == 1
assert len(statistics) >= 5
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
manifest = {'head': subprocess.check_output(['git', 'rev-parse', 'HEAD']).decode().strip(),
            'experiments': checked, 'model_statistics': statistics, 'exact_controls': controls,
            'rejected_controls': rejected_controls,
            'main_runner_sha256': digest(root / 'build/Windows/editor/tools/editor/rgn.editor-report.exe'),
            'main_archive_sha256': digest(root / 'build/Windows/editor/native/librgn_native.a'),
            'CPU_qualification': False, 'all_experiments_rejected': True,
            'external_source_commit': '06ec70585dc4ad73177580a4ef91138335fd4d24'}
(report / 'receipt.json').write_text(json.dumps(manifest, indent=2) + '\n')
for filename in ('build_probe.py', 'replay_probe.py', 'retain_report.py', 'check_archives.py',
                 'archive-isolation.json', 'current_modes.py'):
    shutil.copy2(out / filename, report / filename)
print(json.dumps({'experiments': checked, 'models': statistics, 'controls': controls,
                  'rejected_controls': rejected_controls}, indent=2))
