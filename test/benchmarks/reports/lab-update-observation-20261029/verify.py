"""Verify retained physical-observation evidence without running Jolt or builds."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def manifest(archive):
    table = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(table) | {'MANIFEST.json'}
    for name, expected in table.items():
        assert archive.getmember(name).size == expected['bytes']
        assert hashlib.file_digest(archive.extractfile(name), 'sha256').hexdigest() == expected['sha256'], name


def receipt(read, name, tests):
    data = json.loads(read(name))
    assert data['passed'] and set(data['selected_tests']) == set(tests)
    assert data['selection']['java'] is False


def final_metrics(data):
    assert b'update_variants=288 late_failures=252 observation_mismatches=0 preflight_refusals=576' in data


def csv(archive, prefix):
    return {Path(n).name: sha(archive.extractfile(n).read()) for n in archive.getnames()
            if n.startswith(prefix) and n.endswith('.csv')}


def verify(folder, check_source):
    root = folder.parents[3]
    q = json.loads((folder/'qualification.json').read_text())
    with (folder/'evidence.tar.xz').open('rb') as stream:
        assert hashlib.file_digest(stream, 'sha256').hexdigest() == q['archive_sha256']
    assert (folder/'evidence.tar.xz').stat().st_size == q['archive_bytes']
    retired = json.loads((folder/'storage.json').read_text(encoding='utf-8-sig'))
    assert retired['owner_files_removed'] == q['owner_files']
    assert retired['owner_logical_bytes_removed'] == q['owner_logical_bytes']
    assert retired['cache_files_removed'] == 17 and retired['cache_logical_bytes_removed'] == 4776918
    assert retired['logical_bytes_removed'] == retired['owner_logical_bytes_removed'] + 4776918
    assert retired['archive_verified'] and retired['linux_scratch_retired']
    assert not retired['owner_remaining'] and not retired['vhd_contraction_claimed']
    with tarfile.open(folder/'evidence.tar.xz') as archive:
        manifest(archive)
        read = lambda n: archive.extractfile(n).read()
        storage = json.loads(read('owner/linux-storage.json'))
        assert storage['metadata_current_matches_original']
        assert not storage['matching_live_processes'] and not any(storage['scratch_exists'].values())
        receipt(read, q['windows_full_receipt'], q['full_tests'])
        receipt(read, q['windows_final_receipt'], ['rgn.lab-update-observation'])
        final_metrics(read('owner/windows-expanded-LastTest.log'))
        windows_policy = json.loads(read(q['windows_policy_receipt']))
        assert windows_policy['passed'] and windows_policy['python_tests'] == ['test_development_scopes.py']
        policy_log = str(Path(q['windows_policy_receipt']).parent/'python-test_development_scopes.log').replace('\\', '/')
        assert b'Ran 9 tests' in read(policy_log)
        for line in [b'nonfinite_agent_refusals=18', b'nonfinite_other_cases=51 unexpected_admissions=0',
                     b'finite_scalar_boundaries=20', b'physical_body_variants=18 holds=576 invalid_step_refusals=72']:
            assert line in read('owner/windows-LastTest.log')
        red = json.loads(read(q['red_receipt']))
        assert not red['passed'] and red['stages'][2]['passed']
        assert b'update_variants=96 late_failures=84 observation_mismatches=84' in read(q['red_tests_log'])
        replay = json.loads(read('owner/reference-replay.json'))
        assert replay['reference-replay']['exit'] == 1
        assert all(replay[n]['exit'] == 0 for n in ['reference-compile', 'reference-archive', 'reference-link'])
        assert b'update_variants=288 late_failures=252 observation_mismatches=252' in read('owner/reference-replay.log')
        assert replay['inputs']['original_world_sha256_lf'] == sha(read('owner/original/test/lab/src/physics_world.cpp').replace(b'\r\n', b'\n'))
        assert replay['inputs']['fixture_sha256_lf'] == q['source_sha256_lf']['test/lab/tests/update_observation_tests.cpp']
        parent = root/q['parent_archive']
        assert sha(parent.read_bytes()) == q['parent_archive_sha256']
        with tarfile.open(parent) as old:
            comparison = json.loads(old.extractfile('owner/windows-flat-comparison.json').read())
            assert q['windows_flat_csv'] == {n:v['sha256'] for n,v in comparison['candidate'].items()}
            with tarfile.open(fileobj=io.BytesIO(old.extractfile('owner/linux-final.tar.xz').read())) as old_linux:
                old_csv = csv(old_linux, 'outputs/flat/')
        for phase in ['first', 'final']:
            with tarfile.open(fileobj=io.BytesIO(read('owner/linux-'+phase+'.tar.xz'))) as linux:
                manifest(linux)
                r = lambda n: linux.extractfile(n).read()
                receipt(r, q['linux_'+phase+'_receipt'], q['full_tests'] if phase == 'first' else ['rgn.lab-update-observation'])
                result = json.loads(r('results.json'))
                assert result['metadata_restored'] and result['tools_before'] == result['tools_after']
                if phase == 'first':
                    assert result['stages']['1-strict']['exit'] == 1
                    assert b'EnumCastOutOfRange' in r('1-strict.log')
                    assert result['stages']['0-strict']['exit'] == result['stages']['0-cognitive']['exit'] == 0
                    assert csv(linux, 'outputs/flat/') == old_csv and len(old_csv) == 12
                else:
                    assert all(stage['exit'] == 0 for stage in result['stages'].values())
                    final_metrics(r('LastTest.log'))
                policy = next(n for n in linux.getnames() if n.startswith('policy/') and n.endswith('regression.json'))
                assert json.loads(r(policy))['passed']
                assert b'Ran 9 tests' in r(str(Path(policy).parent/'python-test_development_scopes.log').replace('\\', '/'))
                original = r('ctest-original.cmake')
                owned = original
                for before, after in json.loads(r('ctest-substitutions.json')):
                    owned = owned.replace(before.encode(), after.encode())
                assert owned == r('ctest-owned.cmake')
        deltas = json.loads(read('owner/windows-procedural-deltas.json'))
        assert deltas['frames.ndjson']['counts'] == {'/obstacle_position/y': 1}
        assert set(deltas['summary.json']['counts']) == {'/metrics/initial_query_milliseconds', '/metrics/wall_clock_milliseconds'}
        assert all(json.loads(read('owner/windows-artifacts/summary.json'))['checks'].values())
        for name, expected in q['source_sha256_lf'].items():
            assert sha(read('source/'+name).replace(b'\r\n', b'\n')) == expected
    if check_source:
        for name, expected in q['source_sha256_lf'].items():
            assert sha((root/name).read_bytes().replace(b'\r\n', b'\n')) == expected
    print('288 variants/OS,252 late failures,zero stale observations; original object252 stale. Four Lab contracts/OS; physical-time consumer remains open.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
