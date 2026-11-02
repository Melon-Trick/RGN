"""Verify retained body binding ownership evidence without extraction or a rebuild."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import math
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def stable(value):
    lines, clocks = [], []
    for i, line in enumerate(value.splitlines()):
        if line.startswith('{'):
            item = json.loads(line); metrics = item.get('metrics', {})
            for field in ('initial_query_milliseconds', 'wall_clock_milliseconds'):
                if field in metrics:
                    assert isinstance(metrics[field], (float, int)) and math.isfinite(metrics[field])
                    clocks.append({'line': i, 'field': field, 'value': metrics[field]})
                    metrics[field] = 'CPU measurement retained separately'
            line = json.dumps(item, sort_keys=True, separators=(',', ':'))
        lines.append(line)
    return '\n'.join(lines), clocks


def main():
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'archive.json').read_text(encoding='utf-8'))
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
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
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text(f'{phase}-{platform}/native.log'), re.S))

    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        for phase, code in (('before', 0), ('after', 0), ('repaired', 0)):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == code
        before, final = output('before', platform), output('after', platform)
        assert before.keys() == final.keys() and len(final) == 10
        assert text(f'after-{platform}/native.log').count('Test Passed.') == 10
        assert output('repaired', platform) == {'rgn.lab-physics-branch': final['rgn.lab-physics-branch']}
        for name in before:
            a, ta = stable(before[name]); b, tb = stable(final[name])
            assert a == b and sha(a.encode()) == q[platform]['stable_sha256'][name]
            assert sha(before[name].encode()) == q[platform]['old_sha256'][name]
            assert len(before[name].splitlines()) == q[platform]['old_lines'][name]
            if ta or tb:
                assert q[platform]['timing_changes'][name] == {'before': ta, 'after': tb}
                assert [(r['line'], r['field']) for r in ta] == [(r['line'], r['field']) for r in tb]
        assert sum(q[platform]['old_lines'].values()) == 13752
        assert set(q[platform]['timing_changes']) == {'rgn.lab-physics-admission'}
        assert len(q[platform]['timing_changes']['rgn.lab-physics-admission']['before']) == 38
        layout = re.findall(r'jolt_context_layout bytes=(\d+) alignment=(\d+)', final['rgn.lab-physics-branch'])
        assert len(layout) == 1 and layout == re.findall(r'jolt_context_layout bytes=(\d+) alignment=(\d+)', before['rgn.lab-physics-branch'])
        assert int(layout[0][0]) == q[platform]['context_bytes'] == (1408 if platform == 'windows' else 1568)
        assert int(layout[0][1]) == q[platform]['context_alignment'] == 16
        inputs = data(f'repaired-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 6
        for name, digest in inputs.items():
            assert sha(raw(f'repaired-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        physics = [r for value in final.values() for r in re.findall(r'physical_cohort_case scale=([\d.]+) turn=(\d) category=(\d) completions=(\d+) reads=(\d+) physical_legs=(\d+) steps=(\d+)', value)]
        assert len(physics) == 30 and sum(int(r[6]) for r in physics) == 17625
        assert {int(r[2]) for r in physics} == set(range(5))
        assert sum(int(r[3]) for r in physics) == 108
        assert sum(int(r[4]) for r in physics) == 174
        assert sum(int(r[5]) for r in physics) == 180
        logs = [n.removesuffix('.xz') for n in files if n.startswith(f'after-{platform}/development/') and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
        assert len(logs) == 1
        build = text(logs[0])
        assert 'jolt_context.cpp' in build and 'jolt_branch.cpp' in build and 'Linking CXX' in build
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 12 and len(formats) == 6
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)
    initial, repaired = data('review-initial/results.json'), data('review-repaired/results.json')
    assert len(initial) == 12 and len(repaired) == 2
    assert [(r['source'], r['mode']) for r in initial if r['returncode']] == [('test/lab/tests/support/jolt_context_access.h', 'strict')]
    assert all(r['returncode'] == 0 for r in repaired)
    helper = 'test/lab/tests/support/jolt_context_access.h'
    for platform in ('windows', 'linux'):
        a, b = data(f'after-{platform}/inputs.json'), data(f'repaired-{platform}/inputs.json')
        assert [n for n in a if a[n] != b[n]] == [helper]
        selected = lambda phase: [r for r in text(f'{phase}-{platform}/source/{helper}').splitlines() if r.strip() and not r.startswith('#include')]
        assert selected('after') == selected('repaired')
    rendered = data('render.json')
    assert rendered['returncode'] == 0 and rendered['qualification_sha256'] == sha(raw('qualification.json'))
    assert rendered['csv_sha256'] == sha(raw('layout.csv')) and rendered['png_sha256'] == sha((report / 'layout.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('layout.csv'))))
    assert [list(map(int, r[1:])) for r in table[1:]] == [[1408, 1408, 1568, 1568], [16, 16, 16, 16], [17625, 17625, 17625, 17625]]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: 10 direct CTests/OS, unchanged Context size/alignment and historical facts except retained CPU metrics, 12 qualified reviews, 6 formats and inspected figure.')


if __name__ == '__main__':
    main()
