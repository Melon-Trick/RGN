from pathlib import Path
import collections
import json

OUT = Path(__file__).resolve().parent
rows = json.loads((OUT / 'matrix-final/summary.json').read_text())
key = lambda row: (row['mode'], row['count'], row['topology'], row['transform'], row['order'])
by = {role: {key(row): row for row in rows if row['role'] == role}
      for role in ('reference', 'candidate')}
assert len(rows) == 216 and by['reference'].keys() == by['candidate'].keys()

def functional(value, path=()):
    if isinstance(value, dict):
        return {k: functional(v, (*path, k)) for k, v in value.items()
                if not k.endswith(('_ms', '_ns', '_us'))
                and (*path, k) != ('reservations', 'catalog_result', 'expansions')}
    if isinstance(value, list):
        return [functional(v, path) for v in value]
    return value

result = {'counts': {}, 'lost': [], 'gained': [], 'successful_plan_comparisons': [],
          'safety_audits': sum(row['safety_passed'] for row in rows)}
for role in by:
    result['counts'][role] = {mode: {'passed': sum(r['passed'] for r in by[role].values() if r['mode'] == mode),
                                    'statuses': dict(collections.Counter(str(r['catalog']['status']) for r in by[role].values() if r['mode'] == mode))}
                             for mode in ('legacy', 'explicit')}
for identity, before in by['reference'].items():
    after = by['candidate'][identity]
    if before['passed'] and not after['passed']:
        result['lost'].append(identity)
    if not before['passed'] and after['passed']:
        result['gained'].append(identity)
    if before['passed'] and after['passed']:
        ref = json.loads((OUT / 'matrix-final' / before['case'] / 'report.json').read_text())
        candidate = json.loads((OUT / 'matrix-final' / after['case'] / 'report.json').read_text())
        same = functional(ref) == functional(candidate)
        result['successful_plan_comparisons'].append({'case': identity, 'identical_except_timing_and_catalogue_work': same,
            'reference_work': before['catalog']['expansions'], 'candidate_work': after['catalog']['expansions']})
        assert same, identity
(OUT / 'matrix-comparison.json').write_text(json.dumps(result, indent=2) + '\n')
print(json.dumps({k: v for k, v in result.items() if k != 'successful_plan_comparisons'}, indent=2))
assert not result['lost']
