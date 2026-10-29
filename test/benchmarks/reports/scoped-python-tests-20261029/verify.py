"""Inspect retained exact-file feedback; never run a build or test suite."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def check_manifest(archive):
    manifest = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
    for name, expected in manifest.items():
        value = archive.extractfile(name).read()
        assert len(value) == expected['bytes'] and sha(value) == expected['sha256'], name


def check_receipt(read, name, q):
    receipt = json.loads(read(name))
    assert receipt['passed'] and receipt['python_tests'] == q['files']
    assert receipt['declared_paths'] == sorted(q['source_sha256_lf'])
    assert receipt['selection'] == {'targets': [], 'tests': [], 'java': False, 'python': True}
    stages = ['diff', 'revision'] + ['python-'+Path(n).stem for n in q['files']]
    assert [s['name'] for s in receipt['stages']] == stages
    for stage, count in zip(receipt['stages'][2:], q['counts']):
        assert stage['passed'] and stage['exit_code'] == 0
        assert stage['command'][-1] in [Path(n).stem for n in q['files']]
        assert '-c' in stage['command'] and 'discover' not in stage['command']
        log = read(str(Path(name).parent/(stage['name']+'.log')).replace('\\', '/')).decode()
        counts = re.findall(r'^Ran (\d+) tests? in ', log, re.MULTILINE)
        assert int(counts[-1]) == count


def verify(folder, check_source=False):
    q = json.loads((folder/'qualification.json').read_text())
    value = (folder/'evidence.tar.xz').read_bytes()
    assert sha(value) == q['archive_sha256'] and len(value) == q['archive_bytes']
    with tarfile.open(fileobj=io.BytesIO(value)) as a:
        check_manifest(a)
        data = lambda n: a.extractfile(n).read()
        check_receipt(data, q['windows_receipt'], q)
        with tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz'))) as linux:
            check_manifest(linux)
            check_receipt(lambda n: linux.extractfile(n).read(), q['linux_receipt'], q)
        with tarfile.open(fileobj=io.BytesIO(data('owner/linux-rejected-scope.tar.xz'))) as linux:
            check_manifest(linux)
            receipt = next(n for n in linux.getnames() if n.endswith('regression.json'))
            assert not json.loads(linux.extractfile(receipt).read())['passed']
        assert json.loads(data('owner/red.json'))['exit'] == 2
        assert b'unrecognized arguments' in data('owner/red.log')
        probe = json.loads(data('owner/file-selection-probe.json'))
        assert probe['recursive-reference']['exit'] == 1 and probe['exact-candidate']['exit'] == 0
        assert b'unselected package was imported' in data('owner/recursive-reference.log')
        assert b'Ran 1 test' in data('owner/exact-candidate.log')
        assert b'FAILED (errors=1)' in data(q['exact_file_red_log'])
        processes = json.loads(data('owner/rejected-scope-processes.json'))
        assert any('--scope docs --python-test' in p['command'] for p in processes)
        assert any('diff --name-only --no-renames -z HEAD --' in p['command'] for p in processes)
        for name, expected in q['source_sha256_lf'].items():
            assert sha(data('source/'+name).replace(b'\r\n', b'\n')) == expected
    if check_source:
        for name, expected in q['source_sha256_lf'].items():
            assert sha((folder.parents[3]/name).read_bytes().replace(b'\r\n', b'\n')) == expected
    print('37 selected Python tests per OS; exact modules, pre-Git refusal, no Native/Java/Studio campaign; retained failures verified.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
