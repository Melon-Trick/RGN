"""Verify coherent observation evidence and retained direct contracts without rebuild."""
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


def canonical(value):
    lines, clocks = [], []
    for i, line in enumerate(value.splitlines()):
        if line.startswith('cohort_observation_'):
            continue
        if line.startswith('{'):
            item = json.loads(line)
            metrics = item.get('metrics', {})
            for key in ('initial_query_milliseconds', 'wall_clock_milliseconds'):
                if key in metrics:
                    assert isinstance(metrics[key], (int, float)) and math.isfinite(metrics[key])
                    clocks.append({'line': i, 'field': key, 'value': metrics[key]})
                    metrics[key] = 'retained CPU metric'
            line = json.dumps(item, sort_keys=True, separators=(',', ':'))
        lines.append(line)
    return '\n'.join(lines), clocks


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

    def outputs(name):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text(name), re.S))

    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        expected = outputs(f'reference/jolt-body-binding-20261102/after-{platform}/native.log')
        for phase in ('initial', 'repaired', 'contract-final'):
            expected.update(outputs(f'reference/jolt-scene-capture-20261102/{phase}-{platform}/native.log'))
        assert len(expected) == 15
        for phase in ('initial', 'repaired'):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            assert text(f'{phase}-{platform}/native.log').count('Test Passed.') == 15
            actual = outputs(f'{phase}-{platform}/native.log')
            assert set(actual) == set(expected)
            for name, value in actual.items():
                a, ta = canonical(expected[name])
                b, tb = canonical(value)
                assert a == b and sha(a.encode()) == q[platform]['stable_sha256'][name]
                assert sha(expected[name].encode()) == q[platform]['old_sha256'][name]
                assert len(expected[name].splitlines()) == q[platform]['old_lines'][name]
                if ta or tb:
                    assert name == 'rgn.lab-physics-admission' and len(ta) == len(tb) == 38
                    assert [(r['line'], r['field']) for r in ta] == [(r['line'], r['field']) for r in tb]
                    if phase == 'repaired':
                        assert q[platform]['clocks'][name] == {'before': ta, 'after': tb}
        for category in range(5):
            value = actual['rgn.lab-shared-scene-' + str(category)]
            assert f'cohort_observation_script category={category} cases=18 adapters=2' in value
            rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', r)} for r in value.splitlines() if r.startswith('cohort_observation_jolt ')]
            assert rows == q[platform]['cases'][str(category)]
            assert len(rows) == 24 and {r['variant'] for r in rows} == set(range(24))
            for row in rows:
                assert row['category'] == category and row['bodies'] == 3 and row['updates'] == 0
                assert row['work'] == (2, 5, 5, 3, 3)[category] and row['queries'] == (6, 11, 9, 7, 6)[category]
        assert q[platform]['scripted_cases'] == 90 and q[platform]['real_cases'] == 120
        assert sum(r['work'] for rows in q[platform]['cases'].values() for r in rows) == q[platform]['read_credits'] == 432
        inputs = data(f'repaired-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 10
        for name, digest in inputs.items():
            assert sha(raw(f'repaired-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        logs = [n.removesuffix('.xz') for n in files if n.startswith(f'repaired-{platform}/development/') and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
        assert len(logs) == 1 and 'jolt.cpp' in text(logs[0]) and 'jolt_context.cpp' in text(logs[0])
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 18 and len(formats) == 9
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert any(f['source'] == row['source'] and f['passed'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
    assert len(data('review-initial/results.json')) == 18 and len(data('review-repaired/results.json')) == 12
    render = data('render.json')
    assert render['returncode'] == 0 and render['qualification_sha256'] == sha(raw('qualification.json'))
    assert render['csv_sha256'] == sha(raw('observations.csv')) and render['png_sha256'] == sha((report / 'observations.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('observations.csv'))))
    assert [r[1:] for r in table[1:]] == [['24', str(a), str(b), '0'] for a, b in zip((2, 5, 5, 3, 3), (6, 11, 9, 7, 6))]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values())) <= 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: 15 direct CTests/OS, 90 scripted/120 actual cohort cases per OS, 18 qualified reviews and retained history except two CPU metrics.')


if __name__ == '__main__':
    main()
