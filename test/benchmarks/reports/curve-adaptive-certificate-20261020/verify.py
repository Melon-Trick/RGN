"""Verify retained evidence of a rejected curve-certificate experiment, not delivery."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
assert proof['decision'] == 'rejected' and not proof['production_changes_integrated']
assert not proof['large_ground_delivery_qualified'] and proof['remaining_items_closed'] == 0
with ZipFile(path) as archive:
    assert len(archive.namelist()) == len(proof['manifest'])
    assert set(archive.namelist()) == set(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes']
        assert hashlib.sha256(data).hexdigest() == row['sha256']

    def read(name):
        return json.loads(archive.read(name))

    selections = []
    for name in proof['consumer_reports']:
        report = read(name)
        assert report['passed'] and report['tests'] == 76
        assert all(stage['passed'] for stage in report['stages'])
        selections.append(set(report['selected_tests']))
    assert selections[0] == selections[1]
    assert read(proof['consumer_reports'][1])['publication']
    java = read(proof['java_windows_report'])
    assert java['passed'] and java['publication'] and java['tests'] == 6
    for directory in ['strict-final', 'memory']:
        report = read(directory + '/qualification.json')
        assert report['passed'] and all(stage['exit'] == 0 for stage in report['stages'])
    memory = archive.read('memory/memcheck.log')
    for fact in [b'6,080 allocs, 6,080 frees', b'0 bytes in 0 blocks', b'ERROR SUMMARY: 0 errors']:
        assert fact in memory
    bench = read('benchmarks/regression.json')
    assert bench['passed'] and not bench['failures'] and len(bench['rows']) == 21
    assert all(stage['passed'] for stage in bench['stages'])
    assert sum(row['identical'] for row in bench['rows']) == 17
    assert len(bench['benchmarks']) == 4
    for row in bench['benchmarks'].values():
        timing = row['timing']
        assert timing['passed'] and timing['verdict'] == 'passed'
        assert timing['reference_control']['passed']
    for os_name in ['windows', 'linux']:
        replay = read('studio-' + os_name + '/qualification.json')
        assert not replay['passed'] and len(replay['cases']) == 6
        assert sum(row['passed'] for row in replay['cases']) == 5
        for row in replay['cases']:
            assert row['safety']['safety_passed'] and not row['new_failures']
            assert not row['comparison']['lost_arrivals']
        failed = replay['cases'][0]
        assert failed['comparison']['lost_terminals'] == [7]
        assert failed['comparison']['reference']['observed_terminals'] == 61
        assert failed['comparison']['candidate']['observed_terminals'] == 60
    capture = read('capture-regression/final.json.probe.json')
    assert len(capture['rows']) == 1
    actor = capture['rows'][0]
    assert actor['actor'] == 7 and actor['status'] == 0 and actor['steps'] == 118
    assert actor['public_trace_identical'] and len(actor['states']) == 119
    assert actor['initial']['velocity'] == actor['initial']['acceleration'] == [0, 0, 0]
    assert actor['first_current_fixed_refusal']['body'] == 27
    exact = read('regression-exact/regression.json')
    assert not exact['moving'] and len(exact['fixed']) == 1
    pair = exact['fixed'][0]
    assert pair['a'] == 7 and pair['b'] == 27
    assert pair['parked']['interior_segments'] == 27
    assert pair['parked']['first_interior']['sign'] == -1
    profile = read('profile/qualification.json')
    assert profile['passed'] and profile['native_behavior_identical_except_wall_times']
    assert profile['unknown_percent'] == 0 and not profile['lost_events']
    assert read('recipe/withdrawal.json')['owned_sources_restored_to_base']
    renderer = read('renderer-final/qualification.json')
    assert renderer['passed'] and renderer['default_png_identical']
    docs = read('docs-final/20261020-141449-cd789ca5/regression.json')
    assert docs['passed'] and docs['scope'] == 'docs'
    for name in archive.namelist():
        assert archive.read(name)[:4] != b'\x7fELF', name
print('Verified rejected experiment: 76 contracts/OS, 21 benchmarks, two lost terminals and exact parked-body conflict')
