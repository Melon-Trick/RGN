"""Verify historical evidence without extracting files or rebuilding the SDK."""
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
        native = text(f'{phase}-{platform}/native.log')
        return dict(re.findall(
            r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', native, re.S))

    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        baseline = 'before' if platform == 'windows' else 'before-retry'
        for phase, code in ((baseline, 0), ('portable', 1), ('final', 0)):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == code
        before, final = output(baseline, platform), output('final', platform)
        red = output('portable', platform)['rgn.navigation-service']
        assert 'action_interrupt_publication_fault escaped=1 injected=1 state=5 path=6 pending=0' in red
        assert before.keys() == final.keys() and len(final) == 3
        assert text(f'final-{platform}/native.log').count('Test Passed.') == 3
        result = final['rgn.navigation-service']
        rows = re.findall(
            r'action_interrupt_publication_case scale=([\d.]+) reverse=(\d) category=(\d) injected=(\d) cancelled=(\d)', result)
        assert [list(row) for row in rows] == q[platform]['cases']
        assert len(rows) == len({r[:3] for r in rows}) == 30
        assert {r[0] for r in rows} == {'0.5', '1', '2'}
        assert {r[1] for r in rows} == {'0', '1'} and {r[2] for r in rows} == set('01234')
        assert sum(int(r[3]) for r in rows) == 18 and sum(int(r[4]) for r in rows) == 24
        pattern = (r'action_interrupt_publication_contract_begin\n.*?'
                   r'action_interrupt_publication_contract cases=30 categories=5 '
                   r'cancellations=24 refusals=6 injected=18\n')
        assert len(re.findall(pattern, result, re.S)) == 1
        final['rgn.navigation-service'] = re.sub(pattern, '', result, flags=re.S)
        for name in before:
            assert before[name] == final[name], (platform, name)
            assert sha(before[name].encode()) == q[platform]['old_sha256'][name]
            assert len(before[name].splitlines()) == q[platform]['old_lines'][name]
        assert sum(q[platform]['old_lines'].values()) == 200
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs']
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        fixture = next(name for name in inputs if name.endswith('.h'))
        final_source = text(f'final-{platform}/source/{fixture}')
        assert final_source.replace('#include <rgn/motion/models/navigation_motion_model.h>\n', '') == text(f'portable-{platform}/source/{fixture}')

    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 4 and len(formats) == 2
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)
    rendered = data('render.json')
    assert rendered['returncode'] == 0
    assert rendered['qualification_sha256'] == sha(raw('qualification.json'))
    assert rendered['csv_sha256'] == sha(raw('interruptions.csv'))
    assert rendered['png_sha256'] == sha((report / 'interruptions.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('interruptions.csv'))))
    assert len(table) == 6
    assert [list(map(int, r[1:])) for r in table[1:]] == [[6, 0, 6, 0]] + [[6, 6, 6, 6]] * 3 + [[0, 0, 0, 0]]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files)
    assert storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['linux']['present'] and not storage['overrun']
    print('PASS: red/green on both OS; 30 cases/OS; 3 direct CTests/OS; '
          '200 historical lines/OS; 4 reviews, 2 formats and inspected figure.')


if __name__ == '__main__':
    main()
