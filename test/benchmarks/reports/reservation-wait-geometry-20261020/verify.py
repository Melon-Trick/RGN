"""Verify retained qualification evidence; --current also compares today's source files."""
import argparse
import hashlib
import json
from pathlib import Path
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
    with zipfile.ZipFile(archive) as retained:
        assert set(retained.namelist()) == set(proof['entries'])
        for name, expected in proof['entries'].items():
            assert digest(retained.read(name)) == expected, name
        for name, expected in proof['source_files'].items():
            assert digest(retained.read('frozen/' + name).replace(b'\r\n', b'\n')) == expected, name
            if args.current:
                assert digest((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for name in ('windows', 'linux'):
            data = json.loads(retained.read('validation/' + name + '/regression.json'))
            assert data['passed'] and data['tests'] == 58 and data['publication']
            assert {s['name'] for s in data['stages'] if s['passed']} >= {'build', 'tests', 'java'}
        benchmarks = json.loads(retained.read('benchmarks/regression.json'))
        assert benchmarks['passed'] and len(benchmarks['rows']) == 21
        assert sum(row['identical'] for row in benchmarks['rows']) == 20
        assert benchmarks['benchmarks']['navigation-engine']['timing']['passed']
        assert benchmarks['benchmarks']['navigation-engine']['timing']['reference_control']['passed']
        for role in ('windows', 'linux', 'profiled'):
            result = json.loads(retained.read('cohort/' + role + '/result.json'))
            executed = result['published_execution']
            assert result['conditional_complete'] and result['fits_original_horizon']
            assert result['forecast_steps_charged'] == 5293 <= result['maximum_forecast_steps'] == 8192
            assert len(result['attempts']) == len({row['actor'] for row in result['attempts']})
            assert executed['passed'] and executed['full_state_bit_identity']
            assert executed['published_agents'] == 64 and executed['published_points'] == 1158
            assert executed['actual_native_commands'] == 3087 and executed['certified_wait_commands'] == 1078
            assert executed['exact_continuous_pair_checks'] == 2074464
            assert executed['revision_revocation_commands_refused'] == 3
            assert executed['original_margin_refusal_preserved'] and executed['zero_permitted_tracking_error']
            assert not executed['studio_integration_qualified'] and not executed['global_memory_qualified']
            assert len(executed['actual_traces']) == 3
            for actor in executed['actual_traces']:
                assert len(actor['states']) == executed['runtime_ticks'] + 1
                final = actor['states'][-1]
                assert final['native_arrival'] and final['velocity'] == final['acceleration'] == [0, 0, 0]
        reference = json.loads(retained.read('cohort/reference/result.json'))
        assert not reference['published_execution']['passed']
        assert 'reserved execution refused tick=0' in reference['published_execution']['error']
        profile = json.loads(retained.read('profile/qualification.json'))
        assert profile['passed'] and profile['client_binary_identical'] and profile['native_facts_identical']
        assert profile['unknown_percent'] == 0 and not profile['lost_events']
        identity = json.loads(retained.read('archive-identity.json'))
        assert identity['passed'] and identity['member_count'] == 412 and len(identity['changed']) == 1
        assert identity['changed'][0]['candidate']['name'] == 'navigation_reserved_movement.cpp.o'
        assert b'ERROR SUMMARY: 0 errors' in retained.read('review/memcheck.log')
        assert b'in use at exit: 0 bytes in 0 blocks' in retained.read('review/memcheck.log')
        assert b'reservation_wait_geometry_variants=72' in retained.read('sanitize/sanitized-candidate.log')
        assert b'nonzero retained geometry waits' in retained.read('sanitize/sanitized-reference.log')
        for role in ('reference', 'candidate'):
            assert b'forecast=4 steps=2048' in retained.read('independent-preview/preview-' + role + '.log')
    for name, expected in proof['visuals'].items():
        data = (base / name).read_bytes()
        assert digest(data.replace(b'\r\n', b'\n') if name.endswith('.svg') else data) == expected, name
    print('Qualification ciblée vérifiée ; aucune clôture Ground/remaining ni garantie globale.')


if __name__ == '__main__':
    main()
