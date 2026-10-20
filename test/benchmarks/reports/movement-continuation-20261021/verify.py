"""Verify frozen, scoped evidence; --current additionally compares owned sources."""
import argparse
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    root = base.parents[3]
    proof = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
    archive = base / 'evidence.zip'
    assert proof['passed'] and digest(archive.read_bytes()) == proof['archive_sha256']
    assert not proof['studio_integration_qualified'] and not proof['remaining_closed']
    assert 'docs/edgn/steering.txt' not in proof['source_files']
    with zipfile.ZipFile(archive) as retained:
        def read(name):
            return json.loads(retained.read(name))

        assert set(retained.namelist()) == set(proof['entries'])
        for name, expected in proof['entries'].items():
            assert digest(retained.read(name)) == expected, name
        for name, expected in proof['source_files'].items():
            assert digest(retained.read('frozen/' + name).replace(b'\r\n', b'\n')) == expected, name
            if args.current:
                assert digest((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for platform in ('windows', 'linux'):
            for phase, count in [('qualification', 42), ('final-native', 11)]:
                prefix = 'validation/' + platform + '/' + phase + '/'
                data = read(prefix + 'regression.json')
                assert data['passed'] and data['tests'] == count
                assert all(stage['passed'] for stage in data['stages'])
                suite = ET.fromstring(retained.read(prefix + 'tests.xml'))
                assert int(suite.get('tests')) == count
                assert all(int(suite.get(key, 0)) == 0 for key in ('failures', 'errors', 'skipped', 'disabled'))
                cases = suite.findall('testcase')
                assert len(cases) == count and all(case.find('failure') is None for case in cases)
                names = {case.get('name') for case in cases}
                assert {'rgn.movement-continuation', 'rgn.c-api-movement-continuation', 'rgn.framework'} <= names
                if phase == 'qualification':
                    assert data['publication']
                    assert {'rgn.ground-motion-corpus', 'rgn.java-parity-guard'} <= names
                    output = retained.read(prefix + 'java.log')
                    assert b'RGN Java binding test suite passed' in output
                    assert b':nativeTest' in output and b':verifyPublication' in output
                    assert b'BUILD SUCCESSFUL' in output
            identity = read('archive-' + platform + '.json')
            assert identity['passed'] and identity['all_existing_members_identical_in_order']
            assert identity['old_members'] == 412 and identity['new_members'] == 413
            assert not identity['changed_existing'] and len(identity['added']) == 1
            sdk = identity['archives']['candidate']
            assert read('cohort/' + platform + '/qualification.json')['native_archive_sha256'] == sdk
        red = ET.fromstring(retained.read('clock/red/tests.xml'))
        assert red.get('failures') == '1'
        failed = [case.get('name') for case in red.findall('testcase') if case.find('failure') is not None]
        assert failed == ['rgn.movement-continuation']
        assert b'a rounded absolute interval must not authorize' in retained.read('clock/red/tests.xml')
        for row in read('clock/counterexamples.json'):
            assert row['old_guard_accepts'] and not row['exact']
            actual = Fraction(row['rounded_next']) - Fraction(row['base'])
            assert actual == Fraction(row['exact_real_interval'])
            assert Fraction(row['quantum']) == Fraction(row['exact_requested_interval']) != actual
        facts = []
        for role in ('windows', 'linux', 'profiled'):
            data = read('cohort/' + role + '/result.json')
            run = read('cohort/' + role + '/qualification.json')
            assert run['passed'] and all(stage['exit'] == 0 for stage in run['stages'])
            assert not run['native_object_substitution'] and not run['studio_integration_qualified']
            assert data['conditional_complete'] and data['fits_original_horizon']
            assert data['forecast_steps_charged'] == 5293 <= data['maximum_forecast_steps'] == 8192
            executed = data['published_execution']
            assert executed['passed'] and executed['native_continuation_owner']
            assert executed['frame_ledger_stable'] and executed['owner_credits_released']
            assert executed['owner_retained_bytes'] == 29984 and executed['full_state_bit_identity']
            assert executed['published_agents'] == 64 and executed['published_points'] == 1158
            assert executed['runtime_ticks'] == 1029 and executed['actual_native_commands'] == 3087
            assert executed['certified_wait_commands'] == 1078
            assert executed['exact_continuous_pair_checks'] == 2074464
            assert executed['revision_revocation_commands_refused'] == 3
            assert executed['original_margin_refusal_preserved'] and executed['zero_permitted_tracking_error']
            assert not executed['studio_integration_qualified'] and not executed['global_memory_qualified']
            assert len(executed['actual_traces']) == 3
            for actor in executed['actual_traces']:
                assert len(actor['states']) == executed['runtime_ticks'] + 1
                final = actor['states'][-1]
                assert final['native_arrival'] and final['velocity'] == final['acceleration'] == [0, 0, 0]
            facts.append(data)
        assert facts[0] == facts[1] == facts[2]
        profile = read('profile/qualification.json')
        assert profile['passed'] and profile['client_binary_identical'] and profile['native_facts_identical']
        assert profile['unknown_percent'] == 0 and not profile['lost_events']
        assert profile['samples'] == 427 and profile['weighted_cpu_nanoseconds'] == 8714285601
        linux_sdk = read('archive-linux.json')['archives']['candidate']
        assert read('cohort/profiled/qualification.json')['native_archive_sha256'] == linux_sdk
        bench = read('benchmarks/original/regression.json')
        assert bench['passed'] and not bench['failures'] and len(bench['rows']) == 21
        for row in bench['rows']:
            assert row['identical'] and row['linked']['reference']['sha256'] == row['linked']['candidate']['sha256']
            for role in ('reference', 'candidate'):
                assert next(s for s in bench['stages'] if s['name'] == 'absolute-' + row['name'] + '-' + role)['passed']
        links = read('benchmarks/final/qualification.json')
        assert links['passed'] and links['native_archive_sha256'] == linux_sdk and len(links['rows']) == 21
        assert {row['name'] for row in links['rows']} == {row['name'] for row in bench['rows']}
        for row in links['rows']:
            old = next(r for r in bench['rows'] if r['name'] == row['name'])
            assert row['identical_to_qualified_reference_and_candidate'] and row['inherited_original_absolute_contract']
            assert row['sha256'] == old['linked']['candidate']['sha256']
        for phase in ('review', 'sanitize', 'memcheck'):
            data = read(phase + '/qualification.json')
            assert data['passed'] and all(s['exit'] == 0 for s in data['stages'])
            for name, expected in data.get('sources', {}).items():
                assert digest(retained.read('frozen/' + name)) == expected, (phase, name)
        assert read('memcheck/qualification.json')['sdk_sha256'] == linux_sdk
        for name in ('rgn.movement-continuation', 'rgn.c-api-movement-continuation'):
            output = retained.read('memcheck/' + name + '.log')
            assert b'ERROR SUMMARY: 0 errors' in output
            assert b'All heap blocks were freed -- no leaks are possible' in output
        output = retained.read('sanitize/sanitized-contracts.log')
        assert b'continuation_playback_variants=12' in output and b'continuation_clock_intervals=7' in output
    for name, expected in proof['visuals'].items():
        data = (base / name).read_bytes()
        assert digest(data.replace(b'\r\n', b'\n') if name.endswith('.svg') else data) == expected, name
    print('Qualification ciblée vérifiée ; Studio, neuf refus Ground et remaining restent ouverts.')


if __name__ == '__main__':
    main()
