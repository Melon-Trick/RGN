"""Verify retained curve certification evidence, without claiming collective Ground delivery."""
import csv
import hashlib
import io
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
assert proof['decision'] == 'integrate' and proof['remaining_items_closed'] == 0
assert not proof['large_ground_delivery_qualified']
with ZipFile(path) as archive:
    assert len(archive.namelist()) == len(proof['manifest'])
    assert set(archive.namelist()) == set(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes']
        assert hashlib.sha256(data).hexdigest() == row['sha256']
        assert data[:4] != b'\x7fELF' and data[:2] != b'MZ', name
    for name, digest in proof['source_sha256'].items():
        assert hashlib.sha256(archive.read('frozen-sources/' + name)).hexdigest() == digest

    def read(name):
        return json.loads(archive.read(name))

    selections = []
    for name in proof['consumer_reports']:
        report = read(name)
        assert report['passed'] and report['tests'] == 76 and report['publication']
        assert all(stage['passed'] for stage in report['stages'])
        assert any(stage['name'] == 'java' and stage['passed'] for stage in report['stages'])
        selections.append(set(report['selected_tests']))
    assert selections[0] == selections[1]
    assert {'rgn.trajectory-shape', 'rgn.smoothing-strategy', 'rgn.ground-motion-corpus',
            'rgn.provider-incremental.dungeon', 'rgn.provider-incremental.undulating',
            'rgn.editor-replan-corpus'} <= selections[0]
    for directory in ['strict-final', 'memory']:
        report = read(directory + '/qualification.json')
        assert report['passed'] and all(stage['exit'] == 0 for stage in report['stages'])
    memory = archive.read('memory/memcheck.log')
    for fact in [b'9,542 allocs, 9,542 frees', b'0 bytes in 0 blocks', b'ERROR SUMMARY: 0 errors']:
        assert fact in memory
    for log in ['plain-contracts', 'sanitized-contracts']:
        content = archive.read('memory/' + log + '.log')
        for fact in [b'linear_sampling_properties=3120', b'adaptive_curve_certificate_variants=72',
                     b'incumbent_certificate_variants=72']:
            assert fact in content
    red = read('red-controls/qualification.json')
    assert red['passed']
    exits = {stage['name']: stage['exit'] for stage in red['stages']}
    assert exits['original'] == exits['rejected'] == 1
    assert b'coarse tube rejection must refine a safe curve' in archive.read('red-controls/original.log')
    assert b'certified incumbent' in archive.read('red-controls/rejected.log')

    bench = read('benchmarks/regression.json')
    assert bench['passed'] and not bench['failures'] and len(bench['rows']) == 21
    assert all(stage['passed'] for stage in bench['stages'])
    assert sum(row['identical'] for row in bench['rows']) == 17
    assert len(bench['benchmarks']) == 4
    assert bench['timing_policy']['timing'] == {
        'rounds': 8, 'warmups': 1, 'maximum_regression_percent': 10,
        'jitter_ms': 5, 'reference_controls': True}
    for row in bench['benchmarks'].values():
        timing = row['timing']
        assert timing['passed'] and timing['verdict'] == 'passed'
        assert timing['reference_control']['passed']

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
            assert before['scene'] == after['scene']
            # --observe-stalls may finish before its 3600-step ceiling when all
            # participants have terminal observations. Compare the actual horizon.
            assert before['steps'] == after['steps'] and 0 < after['steps'] <= 3600
            assert row['command'][-2:] == ['3600', '--observe-stalls']
            assert before['simulation_s'] == after['simulation_s']
            original = {actor['index']: actor for actor in before['agents']}
            current = {actor['index']: actor for actor in after['agents']}
            assert set(original) == set(current) == set(range(64))
            for index, actor in original.items():
                candidate = current[index]
                assert actor['arrival_s'] is None or candidate['arrival_s'] is not None
                assert not actor['terminal_observed'] or candidate['terminal_observed']
                assert actor['first_failure'] or not candidate['first_failure']
                assert candidate['body_checks'] == after['steps'] + 1
                assert candidate['body'] == 'checked_samples'
            # A comparison pass is not a successful collective navigation verdict.
            assert before['navigation'] == after['navigation'] == 'failed'
        forward = replay['cases'][0]['comparison']
        assert forward['candidate']['arrived'] == 26
        assert forward['candidate']['observed_terminals'] == 61
    exported = read('export/qualification.json')
    assert exported['passed'] and all(stage['exit'] == 0 for stage in exported['stages'])
    csv_rows = [list(csv.reader(io.StringIO(archive.read('export/' + role + '-incumbent.csv').decode())))
                for role in ['reference', 'candidate']]
    assert [[row[1:] for row in rows] for rows in csv_rows][0] == [row[1:] for row in csv_rows[1]]
    for name in ['incumbent', 'rescue']:
        assert archive.read('export/' + name + '.png')[:8] == b'\x89PNG\r\n\x1a\n'
    profile = read('profile/qualification.json')
    assert profile['passed'] and profile['native_behavior_identical_except_wall_times']
    assert profile['unknown_percent'] == 0 and not profile['lost_events']
    assert profile['binary_sha256'] == read('studio-linux/qualification.json')['candidate_sha256']
    assert b'(3592 samples)' in archive.read('profile/record.log')
    assert archive.read('profile/flamegraph.png')[:8] == b'\x89PNG\r\n\x1a\n'
    serial = read('serial-current-sdk/result.json')
    assert not serial['conditional_complete'] and serial['no_actual_cohort_publication']
    assert serial['forecast_steps_charged'] == serial['maximum_forecast_steps'] == 8192
    assert serial['order'] == [42] and serial['remaining'] == [55, 58]
    assert serial['exact_initial_held_pairs'] == 2016
    assert serial['exact_moving_vs_held_intervals'] == 23247
    assert serial['attempts'][0]['native_trace_identity']
    assert serial['attempts'][1]['preparation_status'] != 0
    docs = read(proof['docs_report'])
    assert docs['passed'] and docs['scope'] == 'docs'
print('Verified: 72 rescues + 72 incumbents, 76 contracts/OS, Java/publication, 21 benchmarks, 12 safe replays; Ground remains open')
