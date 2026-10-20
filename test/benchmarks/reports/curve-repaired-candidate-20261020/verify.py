"""Check diagnostic evidence; private candidate ablations are not delivered navigation."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text())
assert not proof['production_changes'] and not proof['collective_delivery']
assert proof['remaining_items_closed'] == 0
path = folder / proof['archive']['file']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
with ZipFile(path) as archive:
    assert set(archive.namelist()) == set(proof['manifest'])
    assert len(archive.namelist()) == len(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes'] and hashlib.sha256(data).hexdigest() == row['sha256']
        assert data[:4] != b'\x7fELF' and data[:2] != b'MZ'

    def read(name):
        return json.loads(archive.read(name))

    observed = read('fit-diagnostic/result.json')
    for attempt in observed['attempts']:
        for field in ['fitting_queries', 'fitting_status', 'curve_mode', 'route_positions']:
            attempt.pop(field)
    assert observed == read('serial-current-sdk/result.json')
    assert not observed['conditional_complete']
    assert observed['forecast_steps_charged'] == observed['maximum_forecast_steps'] == 8192
    diagnostic = read('fit-diagnostic/result.json')['attempts'][1]
    assert diagnostic['fitting_status'] == 3 and len(diagnostic['fitting_queries']) == 413
    assert sum(q['status'] == 1 for q in diagnostic['fitting_queries']) == 50
    assert all(q['status'] in [0, 1] for q in diagnostic['fitting_queries'])
    points = [q for q in diagnostic['fitting_queries'] if q['from'] == q['to']]
    assert len(points) == 11 and sum(q['status'] == 1 for q in points) == 3
    for directory in ['last-repair-probe', 'dual-certificate-probe']:
        qualified = read(directory + '/qualification.json')
        assert qualified['passed'] and not qualified['production_changed']
        assert all(s['exit'] == 0 for s in qualified['stages'])
        result = read(directory + '/result.json')
        assert result['conditional_complete'] and result['no_actual_cohort_publication']
        assert result['order'] == [42, 55, 58] and not result['remaining']
        assert result['forecast_steps_charged'] == 5293 < result['maximum_forecast_steps'] == 8192
        assert result['exact_initial_held_pairs'] == 2016
        assert result['exact_moving_vs_held_intervals'] == 64764
        assert result['fits_original_horizon']
        for attempt in result['attempts']:
            assert attempt['native_trace_identity'] and attempt['preparation_status'] == 0
            assert attempt['terminal']['velocity'] == attempt['terminal']['acceleration'] == [0, 0, 0]
    failed_recipe = read('last-repair-contracts/qualification.json')
    assert not failed_recipe['red_reproduced'] and failed_recipe['stages'][0]['exit'] == 1
    red = read('last-repair-contracts-final/qualification.json')
    assert red['red_reproduced'] and red['analytic_curve_failures'] == 4464
    assert red['stages'][-1]['exit'] == 1
    green = read('dual-certificate-contracts/qualification.json')
    assert green['passed'] and green['analytic_curve_failures'] == 0
    assert all(stage['exit'] == 0 for stage in green['stages'])
    log = archive.read('dual-certificate-contracts/run.log')
    for fact in [b'linear_sampling_properties=3120', b'adaptive_curve_certificate_variants=72',
                 b'incumbent_certificate_variants=72']:
        assert fact in log
    assert read('docs/regression.json')['passed']
print('Verified unchanged diagnostic, rejected final-only curve, and private dual-candidate feasibility; no delivery closure')
