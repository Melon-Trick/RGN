from pathlib import Path
import contextlib
import io
import json
import os
import shutil
import sys
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/test'))
from regression.core import Report, digest
from regression.policy import load_policy
from regression.timing import assess_metric, environment, measure_benchmark

policy = load_policy(ROOT / 'tools/test/regression/profiles/native-common.json')
rules = dict(policy['metrics'])
rules['resource_pattern'] += '|^cbs_work_units$'
runners = {role: json.loads((OUT / name).read_text()) for role, name in [('reference', 'reference.json'), ('candidate', 'candidate.json')]}
LIVE = Path(tempfile.mkdtemp(prefix='rgn-zero-delta-control-'))

class QuietReport(Report):
    def run(self, *args, **kwargs):
        with contextlib.redirect_stdout(io.StringIO()):
            return super().run(*args, **kwargs)

report = QuietReport(LIVE, scope='2 configured Ground cases; unchanged policy limits and same-reference controls', environment=environment(), timing=policy['timing'], rules=rules, runners=runners)
checks = []
try:
    for case in ('8-island64-1s', '16-doorway64-5s'):
        commands = {}
        for role, runner in runners.items():
            assert digest(Path(runner['path'])) == runner['sha256']
            commands[role] = ['taskset', '-c', str(min(os.sched_getaffinity(0))), sys.executable, str(OUT / 'measure_case.py'), runner['path'], str(OUT / 'reference-campaign' / case / 'scene.json')]
        entry = measure_benchmark(case, commands, policy['timing'], rules, report, 120)
        internal = assess_metric(entry, 'recovery_ms', policy['timing'])
        entry['internal_timing'] = internal
        checks.extend([entry['timing'], internal])
        report.save()
        print(case, entry['timing']['verdict'], internal['verdict'], round(internal['reference_median_ms'], 2), round(internal['candidate_median_ms'], 2), flush=True)
    report.data['passed'] = all(check['passed'] for check in checks)
finally:
    report.save()
    shutil.copytree(LIVE, OUT / 'controlled-final', dirs_exist_ok=True)
