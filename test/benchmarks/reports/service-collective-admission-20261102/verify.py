"""Verify retained, historical evidence without extraction or a native rebuild."""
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
    index = json.loads((report / 'archive.json').read_text())
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes']
    assert sha(archive.read_bytes()) == index['sha256']
    with tarfile.open(archive, 'r:xz') as stream:
        files = {}
        for name, entry in index['files'].items():
            raw = stream.extractfile(entry['member']).read()
            assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256'], name
            files[name] = raw

    def data(name):
        return json.loads(files[name])

    def log(phase, platform):
        name = f'{phase}-{platform}/native.log'
        raw = files[name] if name in files else lzma.decompress(files[name + '.xz'])
        text = raw.decode().replace('\r\n', '\n').replace('\r', '')
        return dict(re.findall(
            r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',
            text, re.S))

    qualification = data('qualification.json')
    fixture = 'modules/rgn-engine/tests/include/rgn/test/service_destination_publication_contract.h'
    for platform in ('windows', 'linux'):
        q = qualification[platform]
        for phase in ('before', 'focused', 'final', 'owner-final', 'contract-final'):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
        before, final = log('before', platform), log('final', platform)
        latest = log('contract-final', platform)
        assert len(before) == len(final) == 5 and before.keys() == final.keys()
        assert list(latest) == ['rgn.navigation-service']
        text = latest['rgn.navigation-service']
        cases = re.findall(
            r'service_collective_case scale=([\d.]+) reverse=(\d) category=(\d) claimed=(\d) closed=(\d+) queries=(\d+)', text)
        sizes = re.findall(
            r'service_collective_size count=(\d+) reverse=(\d) closed=(\d+) untouched=(\d+)', text)
        assert [list(row) for row in cases] == q['cases']
        assert [list(row) for row in sizes] == q['sizes']
        assert len(cases) == len({row[:3] for row in cases}) == 30
        assert {row[2] for row in cases} == set('01234')
        assert sum(int(row[4]) for row in cases) == q['closed'] == 36
        assert sum(row[4] == '0' for row in cases) == q['non_publications'] == 24
        assert sum(int(row[3]) for row in cases) == q['claimed'] == 21
        assert sum(int(row[5]) for row in cases) == q['queries'] == 117
        assert len(sizes) == 10 and {int(row[0]) for row in sizes} == {1, 2, 3, 4, 6}
        assert sum(int(row[2]) for row in sizes) == q['subset_closed'] == 32
        assert all(int(row[0]) == int(row[2]) and int(row[2]) + int(row[3]) == 6 for row in sizes)
        assert 'service_collective_sequential closed=5 refused=1' in text
        pattern = (r'service_collective_contract_begin\n.*?'
                   r'service_collective_contract cases=30 categories=5 completions=36 '
                   r'non_publications=24 shape_refusals=12 replays=21\n')
        assert len(re.findall(pattern, text, re.S)) == 1
        final['rgn.navigation-service'] = re.sub(pattern, '', text, flags=re.S)
        for name in before:
            assert before[name] == final[name], (platform, name)
            assert sha(before[name].encode()) == q['old_sha256'][name]
            assert len(before[name].splitlines()) == q['old_lines'][name]
        assert sum(q['old_lines'].values()) == 12526
        assert data(f'final-{platform}/inputs.json') == q['production_inputs']
        assert data(f'contract-final-{platform}/inputs.json') == q['inputs']
        assert [name for name in q['inputs'] if q['inputs'][name] != q['production_inputs'][name]] == [fixture]

    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 14 and len(formats) == 7
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == qualification['windows']['inputs'][row['source']]
        assert row['lf_sha256'] == qualification['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)

    rendered = data('render.json')
    assert rendered['qualification_sha256'] == sha(files['qualification.json'])
    for figure in rendered['figures']:
        family = figure['family']
        assert figure['returncode'] == 0
        assert sha(files[family + '.csv']) == figure['csv_sha256']
        assert sha((report / (family + '.png')).read_bytes()) == figure['png_sha256']
        rows = list(csv.reader(io.StringIO(files[family + '.csv'].decode())))
        assert len(rows) == 6
        if family == 'cohorts':
            assert [list(map(int, row[1:])) for row in rows[1:]] == [[6, 0, 6, 0]] + [[0, 6, 0, 6]] * 4
        else:
            assert [list(map(int, row)) for row in rows[1:]] == [[n, 2*n, 2*(6-n), 2*n, 2*(6-n)] for n in (1, 2, 3, 4, 6)]
    storage = json.loads((report / 'storage.json').read_text())
    assert storage['logical_files'] == len(files)
    assert storage['logical_bytes'] == sum(len(raw) for raw in files.values())
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] == 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: archive, 5 direct CTests/OS, 30 cohorts + 10 subsets/OS, '
          '12526 historical lines/OS, 14 reviews, 7 formats and 2 figures.')


if __name__ == '__main__':
    main()
