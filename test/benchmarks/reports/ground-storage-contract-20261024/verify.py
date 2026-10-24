"""Verify retained Ground storage evidence, sequentially and without extracting it."""
from pathlib import Path
import argparse
import hashlib
import io
import json
import tarfile
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / 'manifest.json').read_text(encoding='utf-8'))
    qualification = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
    assert qualification['passed']
    for name, digest in manifest['files'].items():
        assert sha((folder / name).read_bytes()) == digest, name
    selected = qualification['selected']
    wanted = set(selected.values()) | {
        'source-qualification.json', 'memory/memcheck.log', 'memory/asan.log',
        'red-linux/assign-memcheck.json', 'red-linux/assign-memcheck.log',
    }
    for system in ['windows', 'linux']:
        wanted |= {f'red-{system}/qualification.json', f'storage-{system}.json',
                   f'storage-{system}.log', f'timer-layout-{system}/qualification.json'}
    evidence = {}
    observed = {}
    with zipfile.ZipFile(folder / 'evidence.zip') as outer:
        assert outer.namelist() == ['evidence.tar.xz']
        with tarfile.open(fileobj=io.BytesIO(outer.read('evidence.tar.xz')), mode='r|xz') as archive:
            for member in archive:
                assert member.isfile() and member.name not in observed
                data = archive.extractfile(member).read()
                observed[member.name] = sha(data)
                if member.name in wanted:
                    evidence[member.name] = data
    assert observed == manifest['archive_members']
    assert set(evidence) == wanted
    load = lambda name: json.loads(evidence[name])
    source = load('source-qualification.json')
    assert source['source_manifest'] == qualification['source_manifest']
    for name, digest in source['source_manifest'].items():
        assert observed['after/' + name] == digest
    for system in ['windows', 'linux']:
        assert load(selected['final-' + system])['tests'] == 17
        assert load(selected['ports-' + system])['tests'] == 5
        for role in ['final', 'ports']:
            assert load(selected[role + '-' + system])['passed']
        old = load(f'red-{system}/qualification.json')['negative']
        assert len(old) == 5 and all(item['exit'] != 0 for item in old)
        capture = load(f'storage-{system}.json')
        assert capture['exit'] == 0 and capture['public_allocation_attempts'] == 775
        assert b'739 refusals, 36 optional-reserve successes' in evidence[f'storage-{system}.log']
        timer = load(f'timer-layout-{system}/qualification.json')
        assert timer['passed'] and timer['rows'][0]['values'] == timer['rows'][1]['values']
    assert load('red-linux/assign-memcheck.json')['invalid_write_reproduced']
    assert b'Invalid write' in evidence['red-linux/assign-memcheck.log']
    memory = load(selected['memory'])
    assert memory['passed'] and memory['asan_ubsan_float_cast_exit'] == 0
    assert memory['memcheck_exit'] == 0
    assert b'56,169 allocs, 56,169 frees' in evidence['memory/memcheck.log']
    assert b'ERROR SUMMARY: 0 errors' in evidence['memory/memcheck.log']
    assert b'All heap blocks were freed' in evidence['memory/memcheck.log']
    review = load(selected['review'])
    assert review['passed'] and len(review['rows']) == 7
    assert all(row['exit'] == 0 for row in review['rows'])
    corpus = load(selected['corpus'])
    assert len(corpus) == 6 and sum(row['pairs'] for row in corpus) == 208
    assert not any(row['collisions'] or row['unreviewed_differences']
                   or not row['stdout_identical'] for row in corpus)
    benchmarks = load(selected['benchmarks'])
    assert benchmarks['passed'] and not benchmarks['failures']
    assert len(benchmarks['rows']) == 21
    assert sum(row['identical'] for row in benchmarks['rows']) == 18
    assert len(benchmarks['benchmarks']) == 3
    for benchmark in benchmarks['benchmarks'].values():
        assert benchmark['timing']['passed'] and benchmark['timing']['verdict'] == 'passed'
    if args.check_source:
        root = folder.parents[3]
        for name, digest in {**source['source_manifest'], **source['public_headers']}.items():
            assert sha((root / name).read_bytes()) == digest, name
    print(f'Verified {len(observed)} retained files, five storage categories, '
          '44 final native/port contracts, 208 pairs and 21 benchmark gates.')


if __name__ == '__main__':
    main()
