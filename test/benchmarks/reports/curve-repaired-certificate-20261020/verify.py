"""Verify bounded curve qualification; this does not close collective Ground delivery."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert proof['decision'] == 'integrate' and proof['remaining_items_closed'] == 0
assert not proof['large_ground_delivery_qualified']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
with ZipFile(path) as archive:
    assert len(archive.namelist()) == len(proof['manifest'])
    assert set(archive.namelist()) == set(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes'] and hashlib.sha256(data).hexdigest() == row['sha256']
        assert data[:4] != b'\x7fELF' and data[:2] != b'MZ', name
    for name, digest in proof['source_sha256'].items():
        assert hashlib.sha256(archive.read('frozen-sources/' + name)).hexdigest() == digest

    def read(name):
        return json.loads(archive.read(name))

    selections = []
    for name in proof['consumer_reports']:
        report = read(name)
        assert report['passed'] and report['tests'] == 76 and report['publication']
        assert all(s['passed'] for s in report['stages'])
        selections.append(set(report['selected_tests']))
    assert selections[0] == selections[1]
    assert {'rgn.trajectory-shape', 'rgn.smoothing-strategy', 'rgn.ground-motion-corpus',
            'rgn.provider-incremental.dungeon', 'rgn.provider-incremental.undulating',
            'rgn.editor-replan-corpus'} <= selections[0]
    for name in proof['interface_reports']:
        report = read(name)
        assert report['passed'] and report['tests'] == 6 and report['publication']
        assert all(s['passed'] for s in report['stages'])
    for name in ['strict-workspace/qualification.json', 'memory-workspace/qualification.json']:
        report = read(name)
        assert report['passed'] and all(s['exit'] == 0 for s in report['stages'])
    mem = archive.read('memory-workspace/memcheck.log')
    for fact in [b'11,901 allocs, 11,901 frees', b'0 bytes in 0 blocks', b'ERROR SUMMARY: 0 errors']:
        assert fact in mem
    for log in ['plain-contracts', 'sanitized-contracts']:
        text = archive.read('memory-workspace/' + log + '.log')
        for fact in [b'linear_sampling_properties=3120', b'adaptive_curve_certificate_variants=72',
                     b'incumbent_certificate_variants=72', b'repaired_certificate_variants=72',
                     b'candidate_state_contracts=7', b'late_certificate_refusals=8']:
            assert fact in text
    assert read('tidy-final/qualification.json')['passed']
    assert read('recipe/extraction-check.json')['old_analytic_assertion_body_identical']
    assert read('red-replayed/qualification.json')['red_reproduced']
    assert archive.read('red-replayed/run.log').count(b'last repaired cubic must receive its own certificate') == 72
    assert read('budget-probe/qualification.json')['minimums'] == {'reference': 2900, 'candidate': 2948}
    assert b'cap=2900 fits=0' in archive.read('budget-probe/candidate-reference-cap.log')
    assert read('budget-workspace/qualification.json')['minimums'] == {'reference': 2900, 'candidate': 2900}
    assert b'cap=2900 fits=1' in archive.read('budget-workspace/candidate-reference-cap.log')
    assert not read('recipe/snapshot-build-stop.json')['linux_pass_claimed']
    assert read('recipe/interface-change.json')['helper_body_identical']
    for role in ['windows', 'linux']:
        rows = read('recipe/' + role + '-interface-identity.json')
        assert all(r['identical'] for k, r in rows.items() if not k.endswith('.exe'))
    pe = read('recipe/windows-reporter-equivalence.json')
    assert pe['identical_except_timestamp_and_checksum']

    bench = read('benchmarks/regression.json')
    assert bench['passed'] and not bench['failures'] and len(bench['rows']) == 21
    assert all(s['passed'] for s in bench['stages'])
    assert sum(row['identical'] for row in bench['rows']) == 17
    assert len(bench['benchmarks']) == 4
    assert bench['timing_policy']['timing'] == {
        'rounds': 8, 'warmups': 1, 'maximum_regression_percent': 10,
        'jitter_ms': 5, 'reference_controls': True}
    for row in bench['benchmarks'].values():
        assert row['timing']['passed'] and row['timing']['verdict'] == 'passed'
        assert row['timing']['reference_control']['passed']

    def outcomes(name):
        return read(name if name in proof['manifest'] else name.removesuffix('.json') + '-outcomes.json')

    for os_name in ['windows', 'linux']:
        replay = read('studio-' + os_name + '/qualification.json')
        assert replay['passed'] and len(replay['cases']) == 6
        for row in replay['cases']:
            assert row['passed'] and row['safety']['safety_passed'] and not row['safety']['errors']
            assert not row['new_failures'] and row['comparison']['passed']
            assert not row['comparison']['lost_arrivals'] and not row['comparison']['lost_terminals']
            case = row['case']
            before = outcomes('references/' + os_name + '/' + case + '/report.json')
            after = outcomes('studio-' + os_name + '/' + case + '/report.json')
            assert before['scene'] == after['scene'] and before['steps'] == after['steps']
            assert before['simulation_s'] == after['simulation_s']
            assert row['command'][-2:] == ['3600', '--observe-stalls']
            left = {a['index']: a for a in before['agents']}
            right = {a['index']: a for a in after['agents']}
            assert set(left) == set(right) == set(range(64))
            for index, actor in left.items():
                current = right[index]
                assert actor['arrival_s'] is None or current['arrival_s'] is not None
                assert not actor['terminal_observed'] or current['terminal_observed']
                assert actor['first_failure'] or not current['first_failure']
                assert current['body_checks'] == after['steps'] + 1 and current['body'] == 'checked_samples'
            assert before['navigation'] == after['navigation'] == 'failed'
    exported = read('export-final/qualification.json')
    assert exported['passed'] and all(exported['sample_comparisons'].values())
    assert all(s['exit'] == 0 for s in exported['stages'])
    assert b'reference_diagnostic_tangent_scale=0.5' in archive.read('export-final/reference-repaired.log')
    for name in ['incumbent', 'original', 'repaired']:
        assert archive.read('export-final/' + name + '.png')[:8] == b'\x89PNG\r\n\x1a\n'
    serial = read('serial-current-sdk/result.json')
    assert serial['conditional_complete'] and serial['no_actual_cohort_publication']
    assert serial['forecast_steps_charged'] == 5293 < serial['maximum_forecast_steps'] == 8192
    assert serial['exact_initial_held_pairs'] == 2016 and serial['exact_moving_vs_held_intervals'] == 64764
    assert serial['order'] == [42, 55, 58] and not serial['remaining']
    assert all(a['native_trace_identity'] for a in serial['attempts'])
    profile = read('profile/qualification.json')
    assert profile['passed'] and profile['native_behavior_identical_except_wall_times']
    assert profile['unknown_percent'] == 0 and not profile['lost_events']
    assert profile['binary_sha256'] == read('studio-linux/qualification.json')['candidate_sha256']
    assert read(proof['docs_report'])['passed']
print('Verified: 72 repaired/72 original/72 incumbent, tight-cap parity, 76 contracts/OS, 21 benchmarks and 12 safe replays; collective Ground remains open')
