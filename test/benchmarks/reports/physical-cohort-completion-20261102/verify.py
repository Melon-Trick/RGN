"""Verify historical physical-cohort evidence without extraction or a rebuild."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import re
import tarfile


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'archive.json').read_text(encoding='utf-8'))
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes']
    assert sha(archive.read_bytes()) == index['sha256']
    with tarfile.open(archive, 'r:xz') as stream:
        files = {}
        for name, entry in index['files'].items():
            value = stream.extractfile(entry['member']).read()
            assert len(value) == entry['bytes'] and sha(value) == entry['sha256'], name
            files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def text(name):
        return raw(name).decode().replace('\r\n', '\n').replace('\r', '')

    def data(name):
        return json.loads(text(name))

    def output(phase, platform):
        return dict(re.findall(
            r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',
            text(f'{phase}-{platform}/native.log'), re.S))

    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        for phase in ('before', 'focused', 'final'):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
        before, final = output('before', platform), output('final', platform)
        assert list(before) == ['rgn.lab-physics-branch'] and len(final) == 6
        assert text(f'final-{platform}/native.log').count('Test Passed.') == 6
        historical = before['rgn.lab-physics-branch']
        assert final['rgn.lab-physics-branch'] == historical
        assert len(historical.splitlines()) == q[platform]['old_lines'] == 12364
        assert sha(historical.encode()) == q[platform]['old_sha256']
        cases = []
        for category in range(5):
            body = final[f'rgn.lab-physical-cohort-{category}']
            rows = re.findall(
                r'physical_cohort_case scale=([\d.]+) turn=(\d) category=(\d) completions=(\d+) reads=(\d+) physical_legs=(\d+) steps=(\d+)', body)
            assert len(rows) == 6 and all(int(r[2]) == category for r in rows)
            assert f'physical_cohort_contract cases=6 category={category}' in body
            cases += rows
        assert [list(r) for r in cases] == q[platform]['cases']
        assert len(cases) == len({r[:3] for r in cases}) == 30
        assert {r[0] for r in cases} == {'0.5', '1', '2'} and {r[1] for r in cases} == {'0', '1'}
        assert sum(int(r[3]) for r in cases) == q[platform]['completions'] == 108
        assert sum(int(r[4]) for r in cases) == q[platform]['reads'] == 174
        assert sum(int(r[5]) for r in cases) == q[platform]['physical_legs'] == 180
        assert sum(int(r[6]) for r in cases) == q[platform]['steps'] == 17625
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 7
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        build_names = [n.removesuffix('.xz') for n in files
                       if n.startswith(f'final-{platform}/development/')
                       and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
        assert len(build_names) == 1
        build = text(build_names[0])
        assert 'physics_branch_tests.cpp' in build and 'Linking CXX executable' in build

    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 12 and len(formats) == 6
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)
    rendered = data('render.json')
    assert rendered['returncode'] == 0
    assert rendered['qualification_sha256'] == sha(raw('qualification.json'))
    assert rendered['csv_sha256'] == sha(raw('cohorts.csv'))
    assert rendered['png_sha256'] == sha((report / 'cohorts.png').read_bytes())
    rows = list(csv.reader(io.StringIO(text('cohorts.csv'))))
    assert len(rows) == 6
    assert [list(map(int, r[1:])) for r in rows[1:]] == [[18, 18, 18, 18]] + [[0, 18, 0, 18]] * 4
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files)
    assert storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['linux']['present'] and not storage['overrun']
    print('PASS: 6 direct CTests/OS, 30 cohorts/180 physical legs/17625 steps/108 closures per OS, '
          '12364 historical lines/OS, 12 reviews, 6 formats and inspected figure.')


if __name__ == '__main__':
    main()
