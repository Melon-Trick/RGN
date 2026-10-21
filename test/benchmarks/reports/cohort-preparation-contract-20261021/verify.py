"""Check the retained bounded-preparation scope; no large Ground closure claim."""
import argparse
from decimal import Decimal
import hashlib
import json
from pathlib import Path
import re
import statistics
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
    proof = json.loads((base/'qualification.json').read_text())
    assert proof['passed'] and not proof['remaining_closed'] and not proof['large_ground_solved']
    assert proof['parent'].startswith('5b83e9ff')
    assert sha((base/'evidence.zip').read_bytes()) == proof['archive_sha256']
    assert sha((base/'cohort-historical.png').read_bytes()) == proof['visual_sha256']
    with zipfile.ZipFile(base/'evidence.zip') as archive:
        def read(name):
            return json.loads(archive.read(name))
        assert set(archive.namelist()) == set(proof['entries'])
        for name, digest in proof['entries'].items():
            assert sha(archive.read(name)) == digest, name
        assert not any('docs/edgn/steering.txt' in name for name in archive.namelist())
        for name in ['README.md', 'verify.py']:
            assert archive.read('report/'+name) == (base/name).read_bytes()
        for name, digest in proof['source_files'].items():
            assert sha(archive.read('frozen/'+name).replace(b'\r\n', b'\n')) == digest, name
            if args.current:
                assert sha((root/name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
        for platform in ['windows', 'linux']:
            for phase, count, java in [('initial', 48, True), ('final', 18, True), ('layout', 2, False)]:
                prefix = 'validation/'+platform+'/'+phase+'/'
                result = read(prefix+'regression.json')
                assert result['passed'] and result['tests'] == count
                assert all(s['passed'] for s in result['stages'])
                tests = ET.fromstring(archive.read(prefix+'tests.xml'))
                assert int(tests.get('tests')) == count
                assert all(int(tests.get(k, 0)) == 0 for k in ['failures', 'errors', 'skipped', 'disabled'])
                cases = {t.get('name'): t for t in tests.findall('testcase')}
                assert set(cases) == set(result['selected_tests'])
                assert all(t.find('failure') is None and t.get('status') == 'run' for t in cases.values())
                if phase != 'initial':
                    assert {'rgn.serial-cohort-preparation', 'rgn.reservation-batch'} <= set(cases)
                if java:
                    output = archive.read(prefix+'java.log')
                    assert b'RGN Java binding test suite passed' in output and b'BUILD SUCCESSFUL' in output
                    assert b':verifyPublication' in output
        extra = read('validation/windows/bindings/regression.json')
        assert extra['passed'] and extra['tests'] == 8 and all(s['passed'] for s in extra['stages'])
        assert b'RGN Java binding test suite passed' in archive.read('validation/windows/bindings/java.log')
        layout = read('layout-binaries.json')
        assert layout['passed'] and layout['windows_native_archive_identical']
        assert layout['before']['windows']['native/librgn_native.a'] == layout['after']['windows']['native/librgn_native.a']
        assert layout['before']['linux'] == layout['after']['linux'] and layout['linux_binaries_identical']
        assert not layout['windows_executable_identity_claimed']
        review = read('review/qualification.json')
        assert review['passed'] and len(review['sources']) == 7 and len(review['stages']) == 12
        assert all(s['exit'] == 0 for s in review['stages'])
        for name, digest in review['sources'].items():
            assert sha(archive.read('review-inputs/'+name)) == digest, name
        formatting = read('format.json')
        assert formatting['passed'] and len(formatting['sources']) == 7
        for name, digest in formatting['sources'].items():
            assert sha(archive.read('frozen/'+name).replace(b'\r\n', b'\n')) == digest
        red = read('red/qualification.json')
        assert red['passed'] and [s['exit'] for s in red['stages']] == [0, 0, 1]
        assert b'omitted ledger uses ordinary allocation' in archive.read('red/red.log')
        equivalent = read('equivalence/qualification.json')
        assert equivalent['passed'] and equivalent['variants'] == 7776
        assert archive.read('equivalence/run-reference.stdout') == archive.read('equivalence/run-candidate.stdout')
        memory = read('memory/qualification.json')
        assert memory['passed'] and len(memory['binaries']) == 2
        for name, digest in memory['binaries'].items():
            output = archive.read('memory/'+name+'.log')
            assert b'ERROR SUMMARY: 0 errors' in output and b'All heap blocks were freed' in output
            if args.current:
                assert sha((root/'build/Linux/editor-headless/native/tests'/name).read_bytes()) == digest
        historical = read('historical/qualification.json')
        assert historical['passed'] and len(historical['rows']) == 6
        assert sum(r['navigation'] == 'succeeded' for r in historical['rows']) == 4
        names = set(historical['excluded_cpu_names'])
        assert names == {'build_ms', 'build_phases_ms', 'calculation_ms', 'ground_stages_ns', 'last_audit_ms', 'last_check_ms', 'last_step_ms', 'query_ms', 'recovery_ms'}
        def facts(v):
            if isinstance(v, dict):
                return {k: facts(x) for k, x in v.items() if k not in names}
            if isinstance(v, list):
                return [facts(x) for x in v]
            return v
        for row in historical['rows']:
            assert row['non_cpu_facts_identical']
            assert facts(read('historical/'+row['name']+'/reference.json')) == facts(read('historical/'+row['name']+'/candidate.json'))
        benchmarks = read('benchmarks/regression.json')
        assert benchmarks['passed'] and not benchmarks['failures'] and len(benchmarks['rows']) == 21
        assert all(s['passed'] for s in benchmarks['stages'])
        assert sum(row['identical'] for row in benchmarks['rows']) == 7
        assert len(benchmarks['benchmarks']) == 14
        policy = read('benchmark-policy.json')
        assert policy['timing']['maximum_regression_percent'] == 10 and policy['timing']['jitter_ms'] == 5
        boundaries = read('boundaries.json')
        assert boundaries['passed'] and all(s['exit'] == 0 for s in boundaries['stages'])
        assert max(v['cognitive'] for name in ['kernel', 'adapter'] for v in boundaries['cognitive'][name]) == 21
        for name, item in benchmarks['benchmarks'].items():
            assert item['timing']['passed'] and item['timing']['verdict'] == 'passed'
            assert item['timing']['reference_control']['passed']
            for role in ['reference', 'candidate', 'reference_control']:
                assert len(item['samples'][role]) == policy['timing']['rounds'] == 8
            for index, before in enumerate(item['samples']['reference']):
                after = item['samples']['candidate'][index]
                control = item['samples']['reference_control'][index]
                assert before.keys() == after.keys() == control.keys()
                for key, value in before.items():
                    if re.search(policy['metrics']['timing_pattern'], key):
                        continue
                    if re.search(policy['metrics']['resource_pattern'], key):
                        assert 0 <= Decimal(after[key]) <= Decimal(value) == Decimal(control[key])
                    else:
                        assert value == after[key] == control[key]
            values = item['elapsed_ms']
            med = {role: statistics.median(v) for role, v in values.items()}
            allowed = lambda v: max(v * 1.1, v + 5)
            assert med['candidate'] <= allowed(med['reference'])
            assert med['reference_control'] <= allowed(med['reference']) and med['reference'] <= allowed(med['reference_control'])
        profile = read('profile/qualification.json')
        assert profile['passed'] and profile['samples'] == 108 and not profile['lost_events']
        assert profile['unknown_percent'] == 0 and len(profile['non_cpu_facts_identical']) == 16
        for name in profile['non_cpu_facts_identical']:
            assert facts(read('profile/ordinary/'+name)) == facts(read('profile/profiled/'+name))
        assert equivalent['native_candidate_sha256'] == benchmarks['native_archives']['candidate'] == historical['native_archive_sha256']
        if args.current:
            assert sha((root/'build/Linux/editor-headless/native/librgn_native.a').read_bytes()) == equivalent['native_candidate_sha256']
    print('Bounded cohort contract: SDK, 48+18 contracts per OS, FFM, parity7776, memory, historical consumers,21 benchmarks and profile verified; large Ground remains open')

if __name__ == '__main__':
    main()
