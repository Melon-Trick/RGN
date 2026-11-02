"""Verify retained scene-step evidence without extracting files or rebuilding."""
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
            item = json.loads(line)
            metrics = item.get('metrics', {})
            for field in ('initial_query_milliseconds', 'wall_clock_milliseconds'):
                if field in metrics:
                    assert isinstance(metrics[field], (int, float)) and math.isfinite(metrics[field])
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
        for phase in ('before', 'focused', 'final'):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
        before, final = output('before', platform), output('final', platform)
        assert before.keys() == final.keys() and len(final) == 10
        assert text(f'final-{platform}/native.log').count('Test Passed.') == 10
        body = final['rgn.lab-agent-body']
        rows = re.findall(r'physics_scene_step_case scale=([\d.]+) bodies=(\d+) category=(\d) staged=(\d+) updates=(\d+) completed=(\d+) threw=(\d+)', body)
        assert [list(r) for r in rows] == q[platform]['cases']
        assert len(rows) == len({r[:3] for r in rows}) == 45
        assert {r[1] for r in rows} == {'1', '2', '3'} and {r[2] for r in rows} == set('01234')
        assert sum(int(r[4]) for r in rows) == 36
        assert sum(int(r[5]) for r in rows) == sum(int(r[6]) for r in rows) == 27
        pattern = r'physics_scene_step_contract_begin\n.*?physics_scene_step_contract cases=45 categories=5 updates=36 completions=27 exceptions=27\n'
        assert len(re.findall(pattern, body, re.S)) == 1
        final['rgn.lab-agent-body'] = re.sub(pattern, '', body, flags=re.S)
        for name in before:
            a, ta = stable(before[name]); b, tb = stable(final[name])
            assert a == b and sha(a.encode()) == q[platform]['stable_sha256'][name]
            assert sha(before[name].encode()) == q[platform]['old_sha256'][name]
            assert len(before[name].splitlines()) == q[platform]['old_lines'][name]
            if ta or tb:
                assert q[platform]['timing_changes'][name] == {'before': ta, 'after': tb}
                assert [(r['line'], r['field']) for r in ta] == [(r['line'], r['field']) for r in tb]
        assert sum(q[platform]['old_lines'].values()) == 13704
        assert list(q[platform]['timing_changes']) == ['rgn.lab-physics-admission']
        assert len(q[platform]['timing_changes']['rgn.lab-physics-admission']['before']) == 38
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 4
        assert [n for n in inputs if inputs[n] != q[platform]['production_inputs'][n]] == ['test/lab/tests/support/context_contract.h']
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        physics = [r for value in final.values() for r in re.findall(r'physical_cohort_case scale=([\d.]+) turn=(\d) category=(\d) completions=(\d+) reads=(\d+) physical_legs=(\d+) steps=(\d+)', value)]
        assert len(physics) == 30 and sum(int(r[6]) for r in physics) == 17625
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 8 and len(formats) == 4
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)
    rendered = data('render.json')
    assert rendered['returncode'] == 0 and rendered['qualification_sha256'] == sha(raw('qualification.json'))
    assert rendered['csv_sha256'] == sha(raw('sequencing.csv'))
    assert rendered['png_sha256'] == sha((report / 'sequencing.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('sequencing.csv'))))
    assert [list(map(int, r[1:])) for r in table[1:]] == [[9, 9, 9, 9], [9, 9, 9, 9], [0, 0, 0, 0], [9, 0, 9, 0], [9, 9, 9, 9]]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: 10 direct CTests/OS, 45 sequencing cases/OS, historical facts except two retained CPU metrics, 8 reviews, 4 formats and inspected figure.')


if __name__ == '__main__':
    main()
