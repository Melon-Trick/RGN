"""Verify retained Service cohort evidence without rebuilding or scanning the worktree."""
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
    index = json.loads((report / 'archive.json').read_text())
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

    q = data('qualification.json')
    plan = data('plan.json')
    names = set(plan['paths'] + plan['wiring'])
    assert len(plan['paths']) == 9 and len(names) == 10
    for platform in ('windows', 'linux'):
        old = outputs(f'baseline-{platform}/native.log')
        prior = outputs(f'reference/final-{platform}/native.log')
        assert len(old) == 5 and len(prior) == 11
        for name in old.keys() & prior.keys():
            assert old[name] == prior[name]
        old.update(prior)
        after = outputs(f'final-{platform}/native.log')
        latest = outputs(f'permutation-{platform}/native.log')
        assert set(latest) == {f'rgn.lab-shared-scene-{c}' for c in range(5)}
        assert raw(f'permutation-{platform}/native.log').decode().count('Test Passed.') == 5
        assert data(f'permutation-{platform}/command.json')['returncode'] == 0
        after.update(latest)
        assert len(after) == len(old) == 15 and set(after) == set(old)
        assert raw(f'final-{platform}/native.log').decode().count('Test Passed.') == 15
        assert data(f'final-{platform}/command.json')['returncode'] == 0
        regressions = [name for name in files if name.startswith(f'final-{platform}/development/') and name.endswith('/regression.json')]
        assert len(regressions) == 1 and data(regressions[0])['passed']
        for name, value in after.items():
            stable = '\n'.join(line for line in value.splitlines() if not line.startswith('service_joint_publication '))
            assert stable == old[name].rstrip('\n'), name
            assert sha(old[name].encode()) == q[platform]['old'][name]['sha256']
            assert len(old[name].splitlines()) == q[platform]['old'][name]['lines']
        for category in range(5):
            rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)} for line in after[f'rgn.lab-shared-scene-{category}'].splitlines() if line.startswith('service_joint_publication ')]
            assert len(rows) == 24 and rows == q[platform]['cases'][str(category)]
            assert {r['variant'] for r in rows} == set(range(24))
            assert sum(r['reverse_inputs'] for r in rows) == 12
            for row in rows:
                assert row['category'] == category and row['bodies'] == 3
                assert row['preflight_refused'] == row['predicted_updates'] == 1
                assert row['publications'] == row['live_updates'] == row['completion_claimed'] == (1 if category == 0 else 0)
                assert row['work'] == (8, 5, 7, 7, 6)[category]
        inputs = data(f'permutation-{platform}/inputs.json')
        earlier = data(f'final-{platform}/inputs.json')
        for name in names - {'test/lab/tests/support/shared_scene/service.h'}:
            assert earlier[name] == inputs[name], name
        assert inputs == q[platform]['inputs'] and set(inputs) == names
        for name, digest in inputs.items():
            assert sha(raw(f'permutation-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        if platform == 'windows':
            smoke = data('smoke-windows/inputs.json')
            for name in names:
                if name.startswith('modules/rgn-engine/'):
                    assert smoke[name] == inputs[name], name
        contexts = data(f'compile-context-{platform}.json')
        assert len(contexts) == 3
        for row in contexts:
            assert 'modules/rgn-engine/internal' in row['command'].replace('\\', '/')
        # Require actual compilation evidence for new/changed implementations,
        # not merely a green no-work test run. Windows first compiled the shared
        # owner during smoke; final rebuilt the changed fixture. Linux did both.
        phases = ('smoke-windows', 'final-windows', 'permutation-windows') if platform == 'windows' else ('final-linux', 'permutation-linux')
        logs = [name.removesuffix('.xz') for name in files if any(name.startswith(p + '/development/') for p in phases) and name.removesuffix('.xz').endswith('/build.log')]
        built = '\n'.join(raw(name).decode() for name in logs)
        assert any(name.startswith('permutation-') and 'shared_scene_tests.cpp' in raw(name).decode() for name in logs)
        for source in ('service_cohort.cpp', 'movement_command.cpp', 'shared_scene_tests.cpp'):
            assert source in built
    assert q['windows']['inputs'] == q['linux']['inputs'] and q['windows']['cases'] == q['linux']['cases']
    assert data('artifacts-before-permutation.json') == data('artifacts-after-permutation.json')
    assert len(data('artifacts-after-permutation.json')) == 4
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 18 and len(formats) == 9
    assert {(r['source'], r['mode']) for r in reviews} == {(s, mode) for s in plan['paths'] for mode in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any({**r, 'phase': row['phase']} == row for r in data(row['phase'] + '/results.json'))
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert data('initial-windows/command.json')['returncode'] != 0
    assert any(r['returncode'] != 0 for r in data('review-initial/results.json'))
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('native.csv'))
    assert render['png_sha256'] == sha((report / 'native.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('native.csv').decode())))
    assert table[0] == ['Category', 'Groups', 'Preflight refusals', 'Published bodies', 'Live Updates']
    assert [r[1:] for r in table[1:]] == [['24', '24', '72' if c == 0 else '0', '24' if c == 0 else '0'] for c in range(5)]
    storage = json.loads((report / 'storage.json').read_text())
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] and not storage['overrun']
    assert not storage['linux']['present'] and storage['windows_retired']
    print('PASS: 15 direct CTests/OS, exact history, 120 Service groups/OS, 120 preflight refusals, 24 publications/96 refusals and 18 qualified reviews.')


if __name__ == '__main__':
    main()
