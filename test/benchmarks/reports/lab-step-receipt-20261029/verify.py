"""Inspect retained receipts and actual telemetry; never rebuild or run navigation."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def manifest(archive):
    expected = json.load(archive.extractfile('MANIFEST.json'))
    assert set(archive.getnames()) == set(expected) | {'MANIFEST.json'}
    for name, value in expected.items():
        assert archive.getmember(name).size == value['bytes']
        assert hashlib.file_digest(archive.extractfile(name), 'sha256').hexdigest() == value['sha256']


def journeys(read, prefix):
    success = json.loads(read(prefix + '/success/summary.json'))
    assert success['passed'] and all(success['checks'].values()) and success['metrics']['steps'] == 591
    cases = ['late-' + str(i) for i in range(12)] + ['no-visible-displacement', 'preflight']
    for name in cases:
        base = prefix + '/' + name + '/'
        summary = json.loads(read(base + 'summary.json'))
        scenario = json.loads(read(base + 'input.json'))
        frames = [json.loads(line) for line in read(base + 'frames.ndjson').splitlines() if line]
        event = json.loads(read(base + 'events.ndjson').splitlines()[-1])
        metrics = summary['metrics']
        completed = 0 if name == 'preflight' else 1 if name == 'no-visible-displacement' else 1 + 2 * (int(name[5:]) % 3)
        # input.json contains the exact value promoted from the fixture's float.
        elapsed = completed * scenario['time_step']
        assert not summary['passed'] and summary['checks']['physics_finite']
        assert summary['failure'].startswith('physics step failed:')
        assert metrics['steps'] == completed and metrics['simulation_seconds'] == elapsed
        assert frames[-1]['simulation_time'] == elapsed
        assert event['type'] == 'run_failed' and event['simulation_time'] == elapsed
        if name == 'no-visible-displacement':
            assert elapsed > 0 and frames[0]['position'] == frames[-1]['position'] and len(frames) == 2
        if name == 'preflight':
            assert len(frames) == 1 and 'force is not representable' in summary['failure']


def verify(folder, check_source=False):
    root = folder.parents[3]
    q = json.loads((folder / 'qualification.json').read_text())
    data = (folder / 'evidence.tar.xz').read_bytes()
    assert sha(data) == q['archive_sha256'] and len(data) == q['archive_bytes']
    with tarfile.open(fileobj=io.BytesIO(data)) as a:
        manifest(a)
        read = lambda n: a.extractfile(n).read()
        receipt = lambda key: json.loads(read('owner/' + q['receipts'][key]))
        red = receipt('red-windows')
        assert not red['passed'] and next(s for s in red['stages'] if s['name'] == 'build')['passed']
        red_log = read('owner/' + q['receipts']['red-windows'].replace('regression.json', 'tests.log'))
        expected_red = b'composed_failure_cases=14 finite_mismatches=14 clock_mismatches=13 frame_mismatches=13 event_mismatches=13'
        assert expected_red in red_log and expected_red in read('owner/reference-replay.log')
        reference = json.loads(read('owner/reference-replay.json'))
        assert all(v['exit'] == 0 for k, v in reference.items() if k in ['reference-compile', 'reference-archive', 'reference-link'])
        assert reference['reference-replay']['exit'] == 1
        assert reference['inputs']['fixture_sha256_lf'] == q['source_sha256_lf']['test/lab/tests/physics_admission_tests.cpp']
        # The first Windows candidate has a test reader defect; its other four
        # direct tests pass. The admission/observation fixes are replayed alone.
        first = receipt('windows')
        assert not first['passed'] and len(first['selected_tests']) == 5
        first_log = read('owner/' + q['receipts']['windows'].replace('regression.json', 'tests.log'))
        assert b'80% tests passed, 1 tests failed out of 5' in first_log
        assert b'json.exception.type_error.304' in first_log
        for key, count in [('windows-reader-final', 1), ('windows-expanded', 2), ('windows-header-final', 1)]:
            r = receipt(key)
            assert r['passed'] and len(r['selected_tests']) == count and not r['selection']['java']
        green = b'composed_failure_cases=14 finite_mismatches=0 clock_mismatches=0 frame_mismatches=0 event_mismatches=0 stationary_completed=1'
        direct = b'update_variants=288 late_failures=252 observation_mismatches=0 preflight_refusals=576'
        windows_log = read('owner/windows-expanded-LastTest.log')
        assert green in windows_log and direct in windows_log and b'typed_preflight_causes=6 backend_updates=0' in windows_log
        journeys(read, 'windows-cache/physics-admission-contracts')
        for phase in ['first', 'final']:
            with tarfile.open(fileobj=io.BytesIO(read('owner/linux-' + phase + '.tar.xz'))) as linux:
                manifest(linux)
                lr = lambda n: linux.extractfile(n).read()
                r = json.loads(lr(next(n for n in linux.getnames() if n.startswith('development/') and n.endswith('regression.json'))))
                assert r['passed'] and len(r['selected_tests']) == (5 if phase == 'first' else 1)
                result = json.loads(lr('results.json'))
                assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
                assert green in lr('LastTest.log') and b'composed_success=1 updates=591' in lr('LastTest.log')
                if phase == 'first':
                    assert direct in lr('LastTest.log') and b'typed_preflight_causes=6 backend_updates=0' in lr('LastTest.log')
                    assert result['stages']['1-cognitive']['exit'] == result['stages']['3-strict']['exit'] == 1
                    assert b"'runLab' has cognitive complexity of 86" in lr('1-cognitive.log')
                    assert b'misc-include-cleaner' in lr('3-strict.log')
                    assert all(v['exit'] == 0 for k, v in result['stages'].items() if k not in ['1-cognitive', '3-strict'])
                else:
                    assert all(v['exit'] == 0 for v in result['stages'].values())
                journeys(lr, 'outputs/admission')
                original = lr('ctest-original.cmake')
                for old, new in json.loads(lr('ctest-substitutions.json')):
                    original = original.replace(old.encode(), new.encode())
                assert original == lr('ctest-owned.cmake')
        with tarfile.open(fileobj=io.BytesIO(read('owner/baseline-review.tar.xz'))) as baseline:
            manifest(baseline)
            assert b"'runLab' has cognitive complexity of 86" in baseline.extractfile('cognitive.log').read()
        comparison = json.loads(read('owner/historical-comparison.json'))
        assert sha((root / comparison['parent_archive']).read_bytes()) == comparison['parent_sha256']
        for os in ['windows', 'linux']:
            assert len(comparison[os + '_flat']) == 12
            for name, value in comparison[os + '_procedural'].items():
                if name != 'summary.json':
                    assert value['equal'] and value['before_sha256'] == value['after_sha256']
                else:
                    assert set(value['cpu_differences']) <= {'initial_query_milliseconds', 'wall_clock_milliseconds'}
        for name, expected in q['source_sha256_lf'].items():
            assert sha(read('owner/source/' + name).replace(b'\r\n', b'\n')) == expected
            if check_source:
                assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected
    if (folder / 'storage.json').exists():
        storage = json.loads((folder / 'storage.json').read_text(encoding='utf-8-sig'))
        assert storage['archive_verified'] and not storage['owner_remaining']
        assert storage['owner_files_removed'] == q['owner_files'] and storage['owner_bytes_removed'] == q['owner_bytes']
        assert storage['cache_files_removed'] == len(q['cache_files']) and not storage['vhd_contraction_claimed']
    print('14 composed failures/OS corrected; 288 physical variants and six preflight causes/OS; historical outputs preserved. Inherited runLab cognitive86 remains open.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
