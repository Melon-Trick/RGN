"""Inspect retained CMake evidence; never configure, compile or launch tests."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile


def digest(value):
    return hashlib.sha256(value).hexdigest()


def manifest(archive):
    table = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(table) | {'MANIFEST.json'}
    for name, entry in table.items():
        member = archive.getmember(name)
        assert member.isfile() and member.size == entry['bytes'], name
        assert hashlib.file_digest(archive.extractfile(member), 'sha256').hexdigest() == entry['sha256'], name


def receipt(read, path, skips):
    result = json.loads(read(path))
    assert result['passed']
    files = ['test_native_include_architecture.py', 'test_native_source_inventory.py']
    assert result['python_tests'] == files
    assert result['selection'] == {'targets': [], 'tests': [], 'java': False, 'python': True}
    assert [stage['name'] for stage in result['stages']] == [
        'diff', 'revision', 'python-test_native_include_architecture', 'python-test_native_source_inventory']
    for filename, count, skip in zip(files, [17, 5], skips):
        log = read(str(Path(path).parent/('python-'+Path(filename).stem+'.log')).replace('\\', '/')).decode()
        assert re.search(r'^Ran '+str(count)+r' tests in ', log, re.MULTILINE)
        assert ('OK (skipped='+str(skip)+')' in log) if skip else ('\nOK\n' in log)
    return result


def verify(folder, check_source):
    q = json.loads((folder/'qualification.json').read_text())
    archive_path = folder/'evidence.tar.xz'
    with archive_path.open('rb') as stream:
        assert hashlib.file_digest(stream, 'sha256').hexdigest() == q['archive_sha256']
    assert archive_path.stat().st_size == q['archive_bytes']
    storage = json.loads((folder/'storage.json').read_text(encoding='utf-8-sig'))
    assert storage['logical_bytes_removed'] == q['owner_logical_bytes']
    assert storage['files_removed'] == q['owner_files']
    assert storage['archive_verified'] and storage['linux_scratch_retired']
    assert not storage['scratch_remaining'] and not storage['vhd_contraction_claimed']
    with tarfile.open(archive_path) as archive:
        manifest(archive)
        read = lambda name: archive.extractfile(name).read()
        linux_storage = json.loads(read('owner/linux-storage.json'))
        assert not linux_storage['matching_live_processes']
        assert not any(linux_storage['owned_scratch_exists'].values())
        phases = {}
        for phase in ['baseline', 'candidate']:
            data = json.loads(read('owner/'+phase+'-results.json'))
            assert data['exit'] == 0 and data['termination'] is None
            assert data['tools_before'] == data['tools_after'] == q['linux_tools']
            assert data['includes']['calls'] == 11424
            assert data['includes']['resolution_sha256'] == q['resolution_sha256']
            with tarfile.open(fileobj=io.BytesIO(read('owner/'+phase+'.tar.xz'))) as profile_archive:
                manifest(profile_archive)
                assert json.loads(profile_archive.extractfile('summary.json').read()) == data
            phases[phase] = data
        before, after = (phases[name]['includes'] for name in ['baseline', 'candidate'])
        assert before['candidate_conditions'] == 42212
        assert before['repeated_candidate_conditions'] == 4976
        assert after['candidate_conditions'] == 37236 and after['repeated_candidate_conditions'] == 0
        assert before['file_operations']['RELATIVE_PATH'] == after['file_operations']['RELATIVE_PATH'] == 8938
        for name in ['baseline', 'candidate']:
            helper_rows = [r for r in phases[name]['profile']['rows']
                           if r['location'].startswith('native/cmake/include_resolution.cmake:')]
            realpaths = sum(r['count'] for r in helper_rows if r['operation'] == 'REAL_PATH')
            assert realpaths == q['helper_real_path_calls'][name]
            inventory_realpaths = sum(r['count'] for r in phases[name]['profile']['rows']
                                      if r['location'].startswith('native/cmake/source_inventory.cmake:')
                                      and r['operation'] == 'REAL_PATH')
            assert inventory_realpaths == q['inventory_real_path_calls'][name]
        assert q['helper_real_path_calls'] == {'baseline': 15148, 'candidate': 268}
        assert q['inventory_real_path_calls'] == {'baseline': 120, 'candidate': 123}
        windows = receipt(read, q['windows_receipt'], [3, 1])
        with tarfile.open(fileobj=io.BytesIO(read('owner/linux-contracts.tar.xz'))) as linux:
            manifest(linux)
            assert json.loads(linux.extractfile('command.json').read())['exit'] == 0
            receipt(lambda n: linux.extractfile(n).read(), q['linux_receipt'], [0, 0])
        configure = json.loads(read('owner/windows-configure.json'))
        assert configure['exit'] == 0 and configure['tools_before'] == configure['tools_after'] == q['windows_tools']
        probe = json.loads(read('owner/duplicate-probe.json'))
        assert probe['original']['exit'] == 1 and probe['candidate']['exit'] == 0
        assert b'7 != 4' in read('owner/original-duplicate.log')
        assert b'Ran 1 test' in read('owner/candidate-duplicate.log')
        assert b'\nOK\n' in read('owner/candidate-duplicate.log').replace(b'\r\n', b'\n')
        for name, expected in q['source_sha256_lf'].items():
            assert digest(read('source/'+name).replace(b'\r\n', b'\n')) == expected
            measured = read('owner/measured-source/'+name).replace(b'\r\n', b'\n')
            assert digest(measured) == q['profile_source_sha256_lf'][name]
            final = read('source/'+name).replace(b'\r\n', b'\n')
            footer = (b'\n# Measured workload, metadata counts and limits (no whole-pass CPU claim):\n'
                      b'# test/benchmarks/reports/cmake-include-directories-20261029/README.md.\n')
            assert final == (measured+footer if name == 'native/cmake/include_resolution.cmake' else measured)
        assert set(windows['declared_paths']) == set(q['source_sha256_lf'])
    if check_source:
        for name, expected in q['source_sha256_lf'].items():
            assert digest((folder.parents[3]/name).read_bytes().replace(b'\r\n', b'\n')) == expected
    print('11,424 identical include resolutions; 22 selected tests/OS (Windows four skips); cached configure tools preserved. No global runtime/CPU qualification.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
