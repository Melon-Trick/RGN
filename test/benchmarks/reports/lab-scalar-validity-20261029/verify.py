"""Verify retained Lab scalar evidence without rebuilding or running tests."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def manifest(archive):
    entries = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(entries) | {'MANIFEST.json'}
    for name, expected in entries.items():
        assert archive.getmember(name).size == expected['bytes']
        assert hashlib.file_digest(archive.extractfile(name), 'sha256').hexdigest() == expected['sha256'], name


def body_metrics(data):
    text = data.decode()
    for line in ['nonfinite_agent_refusals=18', 'nonfinite_other_cases=51 unexpected_admissions=0',
                 'finite_scalar_boundaries=20', 'physical_body_variants=18 holds=576 invalid_step_refusals=72']:
        assert line in text, line


def receipt(read, name, expected):
    data = json.loads(read(name))
    assert data['passed'] and data['selected_tests'] == expected
    assert data['selection']['java'] is False and data['selection']['python'] is False
    assert set(data['selection']['targets']) == {'rgn.lab-agent-body', 'rgn.lab-ground-physics', 'rgn.lab'}
    assert data['declared_paths'] == ['test/lab/src/scenario.cpp', 'test/lab/tests/agent_body_tests.cpp']
    assert [s['name'] for s in data['stages']] == ['diff', 'revision', 'build', 'catalog', 'tests']


def csv_hashes(archive, prefix):
    return {Path(n).name: {'bytes': archive.getmember(n).size, 'sha256': sha(archive.extractfile(n).read())}
            for n in archive.getnames() if n.startswith(prefix) and n.endswith('.csv')}


def verify(folder, check_source):
    root = folder.parents[3]
    q = json.loads((folder/'qualification.json').read_text())
    archive_path = folder/'evidence.tar.xz'
    with archive_path.open('rb') as stream:
        assert hashlib.file_digest(stream, 'sha256').hexdigest() == q['archive_sha256']
    assert archive_path.stat().st_size == q['archive_bytes']
    storage = json.loads((folder/'storage.json').read_text(encoding='utf-8-sig'))
    assert storage['owner_logical_bytes_removed'] == q['owner_logical_bytes']
    assert storage['owner_files_removed'] == q['owner_files']
    assert storage['cache_files_removed'] == 17 and storage['cache_logical_bytes_removed'] == 4776918
    assert storage['logical_bytes_removed'] == storage['owner_logical_bytes_removed'] + 4776918
    assert storage['archive_verified'] and storage['linux_scratch_retired']
    assert not storage['owner_remaining'] and not storage['vhd_contraction_claimed']
    with tarfile.open(archive_path) as archive:
        manifest(archive)
        read = lambda name: archive.extractfile(name).read()
        linux_storage = json.loads(read('owner/linux-storage.json'))
        assert linux_storage['metadata_current_matches_original']
        assert not linux_storage['scratch_exists'] and not linux_storage['matching_live_processes']
        receipt(read, q['windows_receipt'], q['selected_tests'])
        body_metrics(read('owner/windows-LastTest.log'))
        red = json.loads(read(q['red_receipt']))
        assert not red['passed'] and red['selected_tests'] == ['rgn.lab-agent-body']
        assert red['stages'][2]['passed'] and not red['stages'][-1]['passed']
        assert b'nonfinite_other_cases=51 unexpected_admissions=5' in read(q['red_tests_log'])
        comparison = json.loads(read('owner/windows-flat-comparison.json'))
        assert comparison['equal'] and comparison['candidate'] == comparison['parent']
        parent_path = root/comparison['parent_archive']
        assert sha(parent_path.read_bytes()) == comparison['parent_archive_sha256']
        with tarfile.open(parent_path) as parent:
            assert csv_hashes(parent, 'windows/flat/') == comparison['candidate']
            assert len(comparison['candidate']) == 12
            with tarfile.open(fileobj=io.BytesIO(parent.extractfile(q['parent_linux_archive']).read())) as old_linux:
                old_csv = csv_hashes(old_linux, 'outputs/flat/')
        with tarfile.open(fileobj=io.BytesIO(read('owner/linux-final.tar.xz'))) as linux:
            manifest(linux)
            receipt(lambda name: linux.extractfile(name).read(), q['linux_receipt'], q['selected_tests'])
            body_metrics(linux.extractfile('LastTest.log').read())
            result = json.loads(linux.extractfile('results.json').read())
            assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
            assert set(result['stages']) == {'configure', 'development', '0-strict', '0-cognitive', '1-strict', '1-cognitive'}
            assert all(stage['exit'] == 0 for stage in result['stages'].values())
            original = linux.extractfile('ctest-original.cmake').read()
            owned = original
            for old, new in json.loads(linux.extractfile('ctest-substitutions.json').read()):
                owned = owned.replace(old.encode(), new.encode())
            assert owned == linux.extractfile('ctest-owned.cmake').read()
            assert csv_hashes(linux, 'outputs/flat/') == old_csv and len(old_csv) == 12
        header = read('source/test/lab/include/rgn/test_lab/scenario.h').decode()
        fields = {(m[1], name) for m in re.finditer(r'struct (\w+) \{(.*?)^};', header, re.M|re.S)
                  for name in re.findall(r'\bfloat (\w+)\s*[{;]', m[2])}
        tests = read('source/test/lab/tests/agent_body_tests.cpp').decode()
        pointers = re.findall(r'&(\w+)::(\w+)', tests)
        assert len(fields) == len(pointers) == 23 and fields == set(pointers)
        for name, expected in q['source_sha256_lf'].items():
            assert sha(read('source/'+name).replace(b'\r\n', b'\n')) == expected
    if check_source:
        for name, expected in q['source_sha256_lf'].items():
            assert sha((root/name).read_bytes().replace(b'\r\n', b'\n')) == expected
    print('69 nonfinite refusals, 20 finite boundaries, 18 body journeys/OS; three direct CTests/OS and 12 unchanged Ground CSV/OS. No global physical qualification.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
