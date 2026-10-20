"""Verify conditional feasibility and retain the orders refused without retries."""
import hashlib
import itertools
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
assert not proof['delivery_qualified'] and proof['remaining_items_closed'] == 0
with ZipFile(path) as archive:
    assert len(archive.namelist()) == len(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes']
        assert hashlib.sha256(data).hexdigest() == row['sha256']

    def read(name):
        return json.loads(archive.read(name))

    initial = read('inputs/rest.json')
    ids = [row['actor'] for row in initial['rows']]
    assert len(ids) == 3 and len(initial['fixed']) == 61
    orders = read('serial-orders-one-attempt/qualification.json')['cases']
    assert {tuple(row['order']) for row in orders} == set(itertools.permutations(ids))
    assert sum(row['conditional_complete'] for row in orders) == 3
    for row in orders:
        assert row['exit'] == 0 and row['attempts'] == 3
        assert set(row['owner_attempt_counts'].values()) == {1}
        name = '-'.join(map(str, row['order']))
        data = read('serial-orders-one-attempt/' + name + '/result.json')
        assert data['no_actual_cohort_publication'] and data['physical_radii_only']
        assert data['exact_initial_held_pairs'] == 2016
        assert data['initial_forecast_steps_charged'] == 4265
        assert data['maximum_forecast_steps'] == 8192
        assert data['forecast_steps_charged'] <= data['maximum_forecast_steps']
        assert data['fits_original_horizon']
        intervals = 0
        for attempt in data['attempts']:
            if attempt.get('native_trace_identity'):
                anchors = attempt['anchors']
                assert anchors[0]['velocity'] == anchors[0]['acceleration'] == [0, 0, 0]
                assert anchors[-1]['velocity'] == anchors[-1]['acceleration'] == [0, 0, 0]
                assert anchors[-1]['position'] == attempt['terminal']['position']
                intervals += len(anchors) - 1
            else:
                assert attempt['route'] == 2 and attempt['route_points'] == 0
        assert data['exact_moving_vs_held_intervals'] == intervals * 63
        if data['conditional_complete']:
            assert data['forecast_steps_charged'] == 5278
            assert intervals == 1013 and data['exact_moving_vs_held_intervals'] == 63819
        else:
            assert len(data['remaining']) == 1 and data['forecast_steps_charged'] == 4955
    earlier = read('serial-orders/qualification.json')['cases']
    assert len(earlier) == 6 and all(row['conditional_complete'] for row in earlier)
    assert sum(max(row['owner_attempt_counts'].values()) > 1 for row in earlier) == 3
    restored = read('restored-runtime/20261020-142144-90e34927/regression.json')
    assert restored['passed'] and restored['tests'] == 6 and restored['publication']
    assert restored['scope'] == 'restored-runtime'
    assert all(stage['passed'] for stage in restored['stages'])
    replay = read('restored-replay/qualification.json')
    assert replay['passed'] and replay['safety']['safety_passed']
    assert not replay['new_failures']
    assert replay['comparison']['candidate']['observed_terminals'] == 61
    assert replay['comparison']['candidate']['arrived'] == 26
    identity = read('restored-replay/identity.json')
    assert identity['native_behavior_identical_except_wall_times']
    assert identity['reference_behavior_sha256'] == identity['candidate_behavior_sha256']
print('Verified: 6 one-attempt orders, 3 conditional completions / 3 refusals, exact all-body waits and native trace identity')
