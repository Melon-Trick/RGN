"""Verify this private certificate's retained evidence, without Ground closure."""
import argparse
import hashlib
import json
from pathlib import Path
import re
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
    assert proof['passed'] and proof['parent'].startswith('e095ece0')
    assert not any(proof[key] for key in [
        'remaining_closed', 'large_ground_solved', 'public_collective_recovery_delivered'])
    assert sha((base / 'evidence.zip').read_bytes()) == proof['archive_sha256']
    assert sha((base / 'continuous-certificate.png').read_bytes()) == proof['visual_sha256']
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
        for name, digest in proof['protected_policy_files'].items():
            assert sha(archive.read('policies/' + name)) == digest, name
            if args.current:
                assert sha((root / name).read_bytes()) == digest, name

        for platform, phase, count in [('windows', 'initial', 78),
                                       ('windows', 'final', 3), ('linux', 'final', 78)]:
            prefix = 'validation/' + platform + '/' + phase + '/'
            result = read(prefix + 'regression.json')
            assert result['passed'] and result['tests'] == count
            assert all(stage['passed'] for stage in result['stages'])
            tests = ET.fromstring(archive.read(prefix + 'tests.xml'))
            assert int(tests.get('tests')) == count
            assert all(int(tests.get(key, 0)) == 0 for key in ['failures', 'errors', 'skipped', 'disabled'])
            cases = {case.get('name') for case in tests.findall('testcase')}
            assert cases == set(result['selected_tests'])
            assert {'rgn.stationary-cohort-certificate', 'rgn.stationary-serial-preparation',
                    'rgn.reservation-batch'} <= cases
            if count == 78:
                assert {'rgn.cbs-reservations', 'rgn.mapf', 'rgn.reservation-execution',
                        'rgn.ground-motion-corpus', 'rgn.editor-replan-corpus'} <= cases
                output = archive.read(prefix + 'java.log')
                assert b'BUILD SUCCESSFUL' in output
                assert b'RGN Java binding test suite passed' in output
                assert b':verifyPublication' in output

        review = read('review-joined.json')
        assert review['passed'] and len(review['sources']) == 4 and len(review['stages']) == 12
        assert all(stage['exit'] == 0 for stage in review['stages'])
        for name, digest in review['sources'].items():
            assert sha(archive.read('frozen/' + name)) == digest, name
        assert not read('failed/clang-conversions/qualification.json')['passed']
        assert not read('failed/direct-includes/qualification.json')['passed']

        memory = read('memory/qualification.json')
        assert memory['passed'] and len(memory['binaries']) == 2
        assert all(stage['exit'] == 0 for stage in memory['stages'])
        for name, digest in memory['binaries'].items():
            output = archive.read('memory/' + name + '.log')
            assert b'All heap blocks were freed' in output and b'ERROR SUMMARY: 0 errors' in output
            if args.current:
                assert sha((root / 'build/Linux/editor-headless/native/tests' / name).read_bytes()) == digest

        benchmark = read('benchmarks/regression.json')
        assert benchmark['passed'] and len(benchmark['rows']) == 21 and not benchmark['failures']
        assert sum(row['identical'] for row in benchmark['rows']) == 20
        assert all(stage['passed'] for stage in benchmark['stages'])
        assert [row['name'] for row in benchmark['rows'] if not row['identical']] == ['navigation-engine']
        measured = benchmark['benchmarks']['navigation-engine']
        assert measured['timing']['passed'] and measured['timing']['verdict'] == 'passed'
        assert measured['timing']['reference_control']['passed'] and measured['checked_metrics'] == 10

        history = read('historical/qualification.json')
        assert history['passed'] and len(history['rows']) == 9
        assert sum(row['navigation'] == 'succeeded' for row in history['rows']) == 4
        cpu = set(history['excluded_cpu_names'])
        def facts(value):
            if isinstance(value, dict):
                return {key: facts(item) for key, item in value.items() if key not in cpu}
            if isinstance(value, list):
                return [facts(item) for item in value]
            return value
        for row in history['rows']:
            assert row['non_cpu_facts_identical']
            assert facts(read('historical/' + row['name'] + '/reference.json')) == facts(
                read('historical/' + row['name'] + '/candidate.json')), row['name']

        real = read('real/qualification.json')
        assert real['passed'] and not real['native_object_substitution']
        done, refused = read('real/exact-host.json'), read('real/requested.json')
        assert done['status'] == 0 and len(done['rows']) == 3 and done['certificates'] == 1
        assert done['certificate_checks'] == 67938 <= done['maximum_certificate_checks'] == 100000
        assert done['total_physical_steps'] == 5293 <= done['maximum_physical_steps'] == 8192
        assert done['candidate_ledger_used'] == 60844 <= done['candidate_ledger_limit'] == 2097152
        assert done['tracking_margin'] == 0 and refused['tracking_margin'] > 0
        assert refused['status'] == 2 and refused['initial_certificate'] != 0
        assert refused['certificate_checks'] == refused['physical_steps'] == 0 and not refused['rows']
        assert done['candidate_ledger_after_release'] == refused['candidate_ledger_after_release'] == 0
        for name in ['exact-host', 'requested']:
            assert read('real/' + name + '.json')['rows'] == read('reference-forecasts/' + name + '.json')['rows']
        for name, digest in real['inputs'].items():
            assert sha(archive.read('inputs/' + name)) == digest, name
        assert read('real-comparison.json')['reference_forecasts_identical']

        profile = read('profile/qualification.json')
        assert profile['passed'] and profile['stdout_identical'] and profile['independent_campaigns'] == 32
        assert profile['samples'] == 1049 and not profile['lost_events'] and profile['unknown_percent'] == 0
        plain, recorded = archive.read('profile/ordinary.log'), archive.read('profile/record.log')
        assert plain and recorded.startswith(plain)
        stacks = archive.read('profile/stacks.perf')
        assert b'PERF_RECORD_LOST' not in stacks
        events = re.findall(rb':\s+(\d+)\s+cpu-clock:u:', stacks)
        assert len(events) == profile['samples']
        assert sum(int(value) for value in events) == profile['weighted_cpu_nanoseconds']
        assert archive.read('profile/flamegraph.svg') == (base / 'flamegraph.svg').read_bytes()
        assert ET.fromstring((base / 'flamegraph.svg').read_bytes()).tag.endswith('svg')
        assert read('format.json')['passed']
        if args.current:
            current = root / 'build/Linux/editor-headless/native/librgn_native.a'
            assert sha(current.read_bytes()) == real['sdk_sha256'] == profile['native_archive_sha256']
    print('Private certificate evidence verified; nine large Ground refusals remain open.')


if __name__ == '__main__':
    main()
