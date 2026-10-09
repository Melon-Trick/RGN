from pathlib import Path
import json

report = Path('test/benchmarks/reports/cbs-closed-departure-20261009')
ees = json.loads((report / 'ees-large/summary.json').read_text())
bounded = json.loads((report / 'bounded-large/summary.json').read_text())
for a, b in zip(ees, bounded, strict=True):
    assert a['name'] == b['name'] and a['source_sha256'] == b['source_sha256']
    assert {k: v for k, v in a['caps'].items() if k != 'search_algorithm'} == {
        k: v for k, v in b['caps'].items() if k != 'search_algorithm'}
    if not a['passed']:
        print(a['name'], json.dumps({mode: {key: row['catalog'][key] for key in (
            'expansions', 'admitted_nodes', 'search_bytes', 'arrival_seconds')}
            for mode, row in (('ees', a), ('bounded', b))}))
