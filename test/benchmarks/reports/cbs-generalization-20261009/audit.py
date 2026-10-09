"""Audit the retained native exploration without converting refusals to arrivals."""
import json
from pathlib import Path

OUT = Path(__file__).resolve().parent
rows = json.loads((OUT / 'maps/summary.json').read_text(encoding='utf-8'))
assert len(rows) == 28
arrivals = [row for row in rows if row['passed']]
refusals = [row for row in rows if not row['passed']]
assert len(arrivals) == 24 and len(refusals) == 4
comparisons = []
for row in arrivals:
    if '-exact-' not in row['name']:
        continue
    other = next(x for x in arrivals if x['name'] == row['name'].replace('-exact-', '-bounded_arrival-'))
    left, right = row['catalog'], other['catalog']
    assert left['status'] == right['status'] == 0
    assert right['arrival_seconds'] <= 1.25 * left['arrival_seconds']
    scenes = [json.loads((OUT / 'maps' / x['name'] / 'scene.json').read_text(encoding='utf-8'))
              for x in (row, other)]
    for scene in scenes:
        scene['reservations']['cbs'].pop('search_algorithm')
        scene['reservations']['cbs'].pop('maximum_objective_factor')
    assert scenes[0] == scenes[1]
    comparisons.append({'name': row['name'], 'exact': left, 'bounded': right,
                        'cost_factor': right['arrival_seconds'] / left['arrival_seconds']})
assert len(comparisons) == 12
for row in refusals:
    data = json.loads((OUT / 'maps' / row['name'] / 'report.json').read_text(encoding='utf-8'))
    assert data['formation']['status'] == 2 and not data['formation']['assignments']
    assert data['reservations']['catalog_result']['expansions'] == 0
(OUT / 'paired-modes.json').write_text(json.dumps(comparisons, indent=2), encoding='utf-8')
(OUT / 'exploration-receipt.json').write_text(json.dumps({
    'arrival_scenes': 24, 'arrived_agents': 72, 'initial_refusals': 4,
    'cost_bound_pairs': 12, 'maximum_observed_cost_factor': max(x['cost_factor'] for x in comparisons),
    'initial_all_arrivals_campaign_passed': False,
    'arrival_and_cost_audit_passed': True}, indent=2), encoding='utf-8')
print((OUT / 'exploration-receipt.json').read_text(encoding='utf-8'))
