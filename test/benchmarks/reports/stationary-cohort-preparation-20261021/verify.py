"""Verify retained private preparation evidence; never claims large Ground closure."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    root = base.parents[3]
    proof = json.loads((base / 'qualification.json').read_text())
    assert proof['passed'] and proof['parent'].startswith('fa3eac0e')
    assert not proof['remaining_closed'] and not proof['large_ground_solved']
    assert not proof['public_collective_recovery_delivered']
    assert sha((base / 'evidence.zip').read_bytes()) == proof['archive_sha256']
    assert sha((base / 'conditional-cohort.png').read_bytes()) == proof['visual_sha256']
    with zipfile.ZipFile(base / 'evidence.zip') as archive:
        def read(name):
            return json.loads(archive.read(name))
        assert set(archive.namelist()) == set(proof['entries'])
        for name, digest in proof['entries'].items():
            assert sha(archive.read(name)) == digest, name
        assert not any('docs/edgn/steering.txt' in name for name in archive.namelist())
        for name in ['README.md', 'verify.py']:
            assert archive.read('report/' + name) == (base / name).read_bytes()
        for name, digest in proof['source_files'].items():
            assert sha(archive.read('frozen/' + name).replace(b'\r\n', b'\n')) == digest, name
            if args.current:
                assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
        for platform in ['windows', 'linux']:
            for phase, count in [('initial', 46), ('final', 13)]:
                prefix = 'validation/' + platform + '/' + phase + '/'
                result = read(prefix + 'regression.json')
                assert result['passed'] and result['tests'] == count
                assert all(stage['passed'] for stage in result['stages'])
                tests = ET.fromstring(archive.read(prefix + 'tests.xml'))
                assert int(tests.get('tests')) == count
                assert all(int(tests.get(key, 0)) == 0 for key in ['failures', 'errors', 'skipped', 'disabled'])
                cases = {case.get('name') for case in tests.findall('testcase')}
                assert cases == set(result['selected_tests'])
                assert {'rgn.stationary-serial-preparation', 'rgn.movement-preparation',
                        'rgn.serial-cohort-preparation'} <= cases
                output = archive.read(prefix + 'java.log')
                assert b'BUILD SUCCESSFUL' in output and b'RGN Java binding test suite passed' in output
                assert b':verifyPublication' in output
        review = read('review/qualification.json')
        assert review['passed'] and len(review['sources']) == 5 and len(review['stages']) == 15
        assert all(stage['exit'] == 0 for stage in review['stages'])
        for name, digest in review['sources'].items():
            assert sha(archive.read('frozen/' + name)) == digest, name
        for prefix in ['red/late-control/', 'red/search-grant/']:
            red = read(prefix + 'qualification.json')
            assert red['passed'] and red['stages'][-1]['exit'] == 1
        assert b'earlier actor revocation' in archive.read('red/late-control/red.log')
        assert b'routing expansions' in archive.read('red/search-grant/red.log')
        assert not read('red/future-occupation/qualification.json')['passed']
        assert read('green/future-margin/qualification.json')['passed']
        memory = read('memory/qualification.json')
        assert memory['passed'] and len(memory['binaries']) == 2
        for name, digest in memory['binaries'].items():
            log = archive.read('memory/' + name + '.log')
            assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
            if args.current:
                assert sha((root / 'build/Linux/editor-headless/native/tests' / name).read_bytes()) == digest
        benchmark = read('benchmarks/qualification.json')
        assert benchmark['passed'] and len(benchmark['rows']) == 21
        assert all(row['identical_to_passed_reference'] for row in benchmark['rows'])
        baseline = read('benchmarks/baseline/regression.json')
        assert baseline['passed'] and len(baseline['rows']) == 21
        assert all(row['identical'] for row in baseline['rows'])
        assert all(stage['passed'] for stage in baseline['stages'])
        by_name = {row['name']: row for row in baseline['rows']}
        for row in benchmark['rows']:
            assert row['sha256'] == by_name[row['name']]['linked']['reference']['sha256']
        history = read('historical/qualification.json')
        assert history['passed'] and len(history['rows']) == 9
        assert sum(row['navigation'] == 'succeeded' for row in history['rows']) == 4
        cpu_names = set(history['excluded_cpu_names'])
        def facts(value):
            if isinstance(value, dict):
                return {key: facts(item) for key, item in value.items() if key not in cpu_names}
            if isinstance(value, list):
                return [facts(item) for item in value]
            return value
        for row in history['rows']:
            reference = facts(read('historical/' + row['name'] + '/reference.json'))
            candidate = facts(read('historical/' + row['name'] + '/candidate.json'))
            for path, before, after in row['admission_decreases']:
                assert path == '.stationary_guidance.peak_preparation_bytes' and 0 <= after < before
                assert reference['stationary_guidance']['peak_preparation_bytes'] == before
                assert candidate['stationary_guidance']['peak_preparation_bytes'] == after
                candidate['stationary_guidance']['peak_preparation_bytes'] = before
            assert reference == candidate, row['name']
        real = read('real/qualification.json')
        assert real['passed'] and not real['native_object_substitution']
        done, refused = read('real/exact-host.json'), read('real/requested.json')
        assert done['status'] == 0 and len(done['rows']) == 3 and done['certificates'] == 1
        assert done['tracking_margin'] == 0 and refused['tracking_margin'] > 0
        assert refused['initial_certificate'] != 0 and refused['rows'] == [] and refused['physical_steps'] == 0
        assert done['total_physical_steps'] == 5293 <= done['maximum_physical_steps'] == 8192
        assert done['candidate_ledger_used'] <= done['candidate_ledger_limit'] == 2097152
        assert done['candidate_ledger_after_release'] == refused['candidate_ledger_after_release'] == 0
        profile = read('profile/qualification.json')
        assert profile['passed'] and profile['stdout_identical'] and profile['independent_campaigns'] == 32
        assert profile['samples'] > 0 and not profile['lost_events'] and profile['unknown_percent'] == 0
        formatting = read('format.json')
        assert formatting['passed'] and len(formatting['sources']) == 8
        tooling = read('tooling.json')
        assert tooling['passed'] and tooling['tests'] == 22
        assert archive.read('profile/flamegraph.svg') == (base / 'flamegraph.svg').read_bytes()
    print('Private cohort evidence verified; nine large Ground refusals remain open.')


if __name__ == '__main__':
    main()
