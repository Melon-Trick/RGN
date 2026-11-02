"""Verify retained collective-intent evidence without building or scanning source files."""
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
    assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
    files = {}
    with tarfile.open(archive, 'r:xz') as stream:
        for name, item in index['files'].items():
            value = stream.extractfile(item['member']).read()
            assert len(value) == item['bytes'] and sha(value) == item['sha256'], name
            files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(name):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', raw(name).decode().replace('\r\n', '\n'), re.S))

    q, plan = data('qualification.json'), data('plan.json')
    assert len(plan['paths']) == 4 and not plan['wiring']
    for platform in ('windows', 'linux'):
        before = outputs(f'baseline-{platform}/native.log')
        after = outputs(f'final-{platform}/native.log')
        latest = outputs(f'joint-{platform}/native.log')
        assert len(before) == len(after) == 17 and set(before) == set(after)
        assert set(latest) == {f'rgn.lab-shared-scene-{c}' for c in range(5)}
        for phase, count in (('baseline', 17), ('final', 17), ('joint', 5)):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            assert raw(f'{phase}-{platform}/native.log').decode().count('Test Passed.') == count
            reports = [name for name in files if name.startswith(f'{phase}-{platform}/development/') and name.endswith('/regression.json')]
            assert len(reports) == 1 and data(reports[0])['passed']
        after.update(latest)
        for name, value in after.items():
            stable = '\n'.join(line for line in value.splitlines() if not line.startswith(('native_intent_cache ', 'service_collective_intents ')))
            assert stable == before[name].rstrip('\n'), name
            assert sha(before[name].encode()) == q[platform]['old'][name]['sha256']
            assert len(before[name].splitlines()) == q[platform]['old'][name]['lines']
        for category in range(5):
            text = after[f'rgn.lab-shared-scene-{category}']
            for key, prefix in (('cases', 'native_intent_cache '), ('intents', 'service_collective_intents ')):
                rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)} for line in text.splitlines() if line.startswith(prefix)]
                assert rows == q[platform][key][str(category)] and len(rows) == 24
                assert {row['variant'] for row in rows} == set(range(24))
                for row in rows:
                    assert row['category'] == category
                    if key == 'intents':
                        assert row['intents'] == 3 and row['preparation_refusals'] == row['preparation_exceptions'] == row['joint_preparations'] == 1
                    else:
                        assert row['response_calls'] == 1 and row['geometric_queries'] > 0
                        assert row['admitted'] == (1 if category == 0 else 0)
                        if category == 0:
                            assert row['cached_queries'] == row['ordinary_queries'] >= row['geometric_queries']
                        else:
                            assert row['cached_queries'] == row['geometric_queries'] and row['ordinary_queries'] == 0
        inputs = data(f'joint-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and set(inputs) == set(plan['paths'])
        baseline = data(f'baseline-{platform}/inputs.json')
        earlier = data(f'final-{platform}/inputs.json')
        for name, digest in inputs.items():
            assert sha(raw(f'joint-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
            assert baseline[name] == data('source-swap.json')[name]['baseline_lf_sha256']
            assert sha(raw(f'baseline-{platform}/source/{name}').replace(b'\r\n', b'\n')) == baseline[name]
            if name != 'test/lab/tests/support/shared_scene/service.h':
                assert earlier[name] == digest
            assert data('restore.json')[name]['restored_mtime_ns'] >= data('restore.json')[name]['old_mtime_ns']
        for phase, expected in (('final', 'service_cohort.cpp'), ('joint', 'shared_scene_tests.cpp')):
            logs = [name.removesuffix('.xz') for name in files if name.startswith(f'{phase}-{platform}/development/') and name.removesuffix('.xz').endswith('/build.log')]
            assert len(logs) == 1 and expected in raw(logs[0]).decode()
    for key in ('inputs', 'cases', 'intents'):
        assert q['windows'][key] == q['linux'][key]
    assert data('artifacts-before-joint.json') == data('artifacts-after-joint.json')
    assert len(data('artifacts-after-joint.json')) == 4
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 8 and len(formats) == 4
    assert {(r['source'], r['mode']) for r in reviews} == {(s, mode) for s in plan['paths'] for mode in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any({**r, 'phase': row['phase']} == row for r in data(row['phase'] + '/results.json'))
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert any(row['returncode'] != 0 for row in data('review-initial/results.json'))
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('native.csv'))
    assert render['png_sha256'] == sha((report / 'native.png').read_bytes())
    rows = list(csv.reader(io.StringIO(raw('native.csv').decode())))
    assert rows[0] == ['Native binding', 'Cases', 'Geometry queries', 'Response reads', 'Admitted']
    for category in range(5):
        cases = q['windows']['cases'][str(category)]
        assert list(map(int, rows[category + 1][1:])) == [len(cases), sum(c['geometric_queries'] for c in cases), sum(c['response_calls'] for c in cases), sum(c['admitted'] for c in cases)]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] and not storage['overrun'] and not storage['linux']['present'] and storage['windows_retired']
    print('PASS: 17 direct CTests/OS, exact history, 120 joint preparations + 240 refusal/throw probes, 120 native intent bindings, 8 matched reviews.')


if __name__ == '__main__':
    main()
