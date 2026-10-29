import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def manifest(a):
    table = json.loads(a.extractfile('MANIFEST.json').read())
    assert set(a.getnames()) == set(table) | {'MANIFEST.json'}
    for n,v in table.items():
        assert a.getmember(n).size == v['bytes'] and hashlib.file_digest(a.extractfile(n),'sha256').hexdigest() == v['sha256']


def verify(folder, check_source):
    q = json.loads((folder/'qualification.json').read_text())
    root = folder.parents[3]
    data = (folder/'evidence.tar.xz').read_bytes()
    assert sha(data) == q['archive_sha256'] and len(data) == q['archive_bytes']
    storage=json.loads((folder/'storage.json').read_text(encoding='utf-8-sig'))
    assert storage['owner_files_removed']==q['owner_files'] and storage['owner_logical_bytes_removed']==q['owner_logical_bytes']
    assert storage['archive_verified'] and not storage['owner_remaining'] and not storage['vhd_contraction_claimed']
    assert storage['cache_files_removed']==22 and storage['obsolete_windows_objects_bytes']==387612
    assert storage['obsolete_linux_objects_bytes']==388408
    with tarfile.open(fileobj=io.BytesIO(data)) as a:
        manifest(a)
        read = lambda n: a.extractfile(n).read()
        before = json.loads(read('owner/objects-before.json'))
        for platform in ['Windows','Linux']:
            assert json.loads(read('owner/objects-'+platform.lower()+'-after.json')) == before[platform]
        for n in ['test/lab/src/lab_runner.cpp','test/lab/src/telemetry.cpp']:
            assert read('source/'+n) == read('owner/original/'+n)
        links = json.loads(read('owner/link-boundaries.json'))
        assert not links['rgn.lab']['wrapped']
        assert links['rgn.lab-update-observation']['wrapped'] and links['rgn.lab-physics-admission']['wrapped']
        w = json.loads(read(q['windows_receipt']))
        assert w['passed'] and len(w['selected_tests']) == 5
        assert w['python_tests'] == ['test_development_scopes.py']
        assert json.loads(read(q['windows_final_receipt']))['passed']
        comparison = json.loads(read('owner/windows-comparison.json'))
        parent = root/comparison['parent_archive']
        assert sha(parent.read_bytes()) == comparison['parent_archive_sha256']
        assert all(comparison['procedural'][n]['equal'] for n in ['frames.ndjson','geometry.ndjson','events.ndjson','scenario.json'])
        with tarfile.open(parent) as old:
            assert comparison['flat'] == json.loads(old.extractfile('owner/windows-comparison.json').read())['flat']
        for phase in ['first','final']:
            with tarfile.open(fileobj=io.BytesIO(read('owner/linux-'+phase+'.tar.xz'))) as linux:
                manifest(linux)
                receipt = next(n for n in linux.getnames() if n.startswith('development/') and n.endswith('regression.json'))
                r = json.loads(linux.extractfile(receipt).read())
                assert r['passed'] and len(r['selected_tests']) == (5 if phase == 'first' else 1)
                result = json.loads(linux.extractfile('results.json').read())
                assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
                if phase == 'first':
                    assert result['stages']['2-strict']['exit'] == 1
                    assert b'misc-include-cleaner' in linux.extractfile('2-strict.log').read()
                    assert all(v['exit'] == 0 for k,v in result['stages'].items() if k != '2-strict')
                else:
                    assert all(v['exit'] == 0 for v in result['stages'].values())
                assert b'composed_success=1 updates=591' in linux.extractfile('LastTest.log').read()
                original = linux.extractfile('ctest-original.cmake').read()
                owned = original
                for old,new in json.loads(linux.extractfile('ctest-substitutions.json').read()):
                    owned = owned.replace(old.encode(),new.encode())
                assert owned == linux.extractfile('ctest-owned.cmake').read()
        for n,v in q['source_sha256_lf'].items():
            assert sha(read('source/'+n).replace(b'\r\n',b'\n')) == v
    if check_source:
        assert all(sha((root/n).read_bytes().replace(b'\r\n',b'\n')) == v for n,v in q['source_sha256_lf'].items())
    print('Five direct Lab tests/OS; composed591 updates; Runner/telemetry source and objects unchanged. Typed failure receipt remains open.')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--check-source',action='store_true')
    verify(Path(__file__).resolve().parent,p.parse_args().check_source)
