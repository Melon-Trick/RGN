"""Verify bounded capture, detached replay and retained regressions without rebuild."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'archive.json').read_text(encoding='utf-8'))
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
    files = {}
    with tarfile.open(archive, 'r:xz') as stream:
        for name, entry in index['files'].items():
            value = stream.extractfile(entry['member']).read()
            assert len(value) == entry['bytes'] and sha(value) == entry['sha256']
            files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def text(name):
        return raw(name).decode().replace('\r\n', '\n')

    def data(name):
        return json.loads(raw(name))

    def output(name):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text(name), re.S))

    def historic(value):
        return ''.join(r for r in value.splitlines(keepends=True) if not r.startswith('shared_scene_capture '))

    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        old = output(f'reference/jolt-body-binding-20261102/after-{platform}/native.log')
        expected = {n: v for n, v in old.items() if n == 'rgn.lab-physics-branch' or n.startswith('rgn.lab-physical-cohort-')}
        expected.update(output(f'reference/jolt-shared-scene-20261102/final-{platform}/native.log'))
        initial = output(f'initial-{platform}/native.log')
        final = output(f'repaired-{platform}/native.log')
        latest = output(f'contract-final-{platform}/native.log')
        assert len(initial) == len(expected) == 11 and set(initial) == set(expected)
        assert len(final) == 6 and len(latest) == 5
        final.update(latest)
        assert set(final) == {'rgn.lab-physics-branch', *('rgn.lab-shared-scene-' + str(i) for i in range(5))}
        for phase, count in (('initial', 11), ('repaired', 6), ('contract-final', 5)):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            assert text(f'{phase}-{platform}/native.log').count('Test Passed.') == count
        for name, value in expected.items():
            assert historic(initial[name]) == value
            assert sha(value.encode()) == q[platform]['old_sha256'][name]
            assert len(value.splitlines()) == q[platform]['old_lines'][name]
            if name in final:
                assert historic(final[name]) == value
        for category in range(5):
            name = 'rgn.lab-shared-scene-' + str(category)
            rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', r)} for r in final[name].splitlines() if r.startswith('shared_scene_capture ')]
            assert rows == q[platform]['captures'][str(category)]
            assert len(rows) == 24 and {r['variant'] for r in rows} == set(range(24))
            for row in rows:
                assert row['category'] == category and row['bodies'] == 5 and row['frames'] == 32
                assert row['work'] == 36 and row['detached'] == row['exact'] == row['initial_exact'] == row['clock_exercised'] == 1
                assert 0 < row['snapshot_bytes'] <= 16384
        inputs = data(f'contract-final-{platform}/inputs.json')
        assert len(inputs) == 9 and inputs == q[platform]['inputs']
        for name, digest in inputs.items():
            assert sha(raw(f'contract-final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        middle = data(f'repaired-{platform}/inputs.json')
        assert [n for n in inputs if inputs[n] != middle[n]] == ['test/lab/tests/shared_scene_tests.cpp']
        branch = re.findall(r'driver_layout branch_bytes=(\d+)', final['rgn.lab-physics-branch'])
        context = re.findall(r'jolt_context_layout bytes=(\d+) alignment=(\d+)', final['rgn.lab-physics-branch'])
        assert len(branch) == len(context) == 1
        assert int(branch[0]) == q[platform]['branch_bytes'] == 1376
        assert int(context[0][0]) == q[platform]['context_bytes'] == (1408 if platform == 'windows' else 1568)
        assert int(context[0][1]) == q[platform]['context_alignment'] == 16
        logs = [n.removesuffix('.xz') for n in files if n.startswith(f'initial-{platform}/development/') and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
        assert len(logs) == 1
        build = text(logs[0])
        for name in ('jolt_scene_capture.cpp', 'jolt_branch.cpp', 'jolt_context.cpp', 'physics_branch_tests.cpp', 'shared_scene_tests.cpp'):
            assert name in build
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 16 and len(formats) == 8
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['passed'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
    initial = data('review-initial/results.json')
    assert len(initial) == 16 and len(data('review-repaired/results.json')) == 6 and len(data('review-contract/results.json')) == 2
    assert {(r['source'], r['mode']) for r in initial if r['returncode']} == {
        ('test/lab/tests/support/jolt_context_access.h', 'strict'), ('test/lab/tests/shared_scene_tests.cpp', 'strict')}
    render = data('render.json')
    assert render['returncode'] == 0 and render['qualification_sha256'] == sha(raw('qualification.json'))
    assert render['csv_sha256'] == sha(raw('captures.csv')) and render['png_sha256'] == sha((report / 'captures.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('captures.csv'))))
    assert len(table) == 6
    for i, row in enumerate(table[1:]):
        values = []
        for platform in ('windows', 'linux'):
            sizes = [r['snapshot_bytes'] for r in q[platform]['captures'][str(i)]]
            values.append(f'{min(sizes)} / {max(sizes)}')
        assert row[1:] == values + ['768', '36']
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: 11 retained direct contracts/OS; 120 closed captures and 3840 exact detached Updates/OS; 16 source reviews, unchanged layouts and inspected figure.')


if __name__ == '__main__':
    main()
