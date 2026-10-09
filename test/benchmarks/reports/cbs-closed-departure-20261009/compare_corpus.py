from pathlib import Path
import csv
import json
import subprocess
import sys

root = Path.cwd()
out = root / 'build/cbs-closed-departure-20261009'
binary = root / 'build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe'
sys.path.insert(0, str(root / 'tools/test'))
from regression.core import compare_metrics

results = []
for mode, original in (('configured', 'configured.csv'), ('ees', 'ees.csv')):
    target = out / (mode + '.csv')
    args = [str(binary), str(target)]
    if mode == 'ees':
        args.append('--ees')
    run = subprocess.run(args, capture_output=True, text=True, check=True)
    (out / (mode + '-corpus.log')).write_text(run.stdout + run.stderr)
    reference = root / 'test/benchmarks/reports/cbs-ees-20261009' / original
    with reference.open() as stream:
        before = list(csv.DictReader(stream))
    with target.open() as stream:
        after = list(csv.DictReader(stream))
    assert len(before) == len(after) == 3456
    checked = 0
    for expected, actual in zip(before, after, strict=True):
        checked += compare_metrics(expected, actual, {
            'timing_pattern': '$^', 'resource_pattern': '^optimized_work$',
        })
    results.append({'mode': mode, 'rows': len(after), 'checked': checked,
                    'before_work': sum(int(r['optimized_work']) for r in before),
                    'after_work': sum(int(r['optimized_work']) for r in after),
                    'changed_rows': sum(b['optimized_work'] != a['optimized_work']
                                        for b, a in zip(before, after, strict=True)),
                    'all_other_values_exactly_equal': True})
(out / 'corpus-regression.json').write_text(json.dumps(results, indent=2) + '\n')
print(json.dumps(results), flush=True)
