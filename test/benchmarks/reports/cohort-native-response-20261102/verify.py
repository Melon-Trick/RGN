"""Verify shared native/physical response evidence without rebuilding."""
from pathlib import Path
import hashlib
import csv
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
            assert len(value) == item['bytes'] and sha(value) == item['sha256']
            files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(name):
        text = raw(name).decode().replace('\r\n', '\n')
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text, re.S))

    q = data('qualification.json')
    assert set(q) == {'windows', 'linux'}
    for platform in ('windows', 'linux'):
        before = outputs(f'reference/initial-{platform}/native.log')
        after = outputs(f'final-{platform}/native.log')
        assert len(after) == 11 and set(after) == set(before)
        assert raw(f'final-{platform}/native.log').decode().count('Test Passed.') == 11
        assert data(f'final-{platform}/command.json')['returncode'] == 0
        for name, value in after.items():
            stable = '\n'.join(line for line in value.splitlines() if not line.startswith('cohort_native_response '))
            assert stable == before[name].rstrip('\n')
            assert sha(before[name].encode()) == q[platform]['old'][name]['sha256']
            assert len(before[name].splitlines()) == q[platform]['old'][name]['lines']
        for category in range(5):
            rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                    for line in after[f'rgn.lab-shared-scene-{category}'].splitlines()
                    if line.startswith('cohort_native_response ')]
            assert len(rows) == 24 and rows == q[platform]['cases'][str(category)]
            assert {r['variant'] for r in rows} == set(range(24))
            for r in rows:
                assert r['category'] == category and r['bodies'] == r['prepared'] == 3
                assert r['predicted_updates'] == 1 and r['published'] == (3 if category == 0 else 0)
                assert r['live_updates'] == (1 if category == 0 else 0)
        assert q[platform]['joint_predictions'] == 120 and q[platform]['native_responses'] == 360
        assert q[platform]['published_bodies'] == 72 and q[platform]['refused_groups'] == 96
        assert q[platform]['warmup_updates'] + q[platform]['joint_predictions'] + q[platform]['live_updates'] == q[platform]['new_updates'] == 3984
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 9
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        logs = [name.removesuffix('.xz') for name in files
                if name.startswith(f'final-{platform}/development/')
                and (name.endswith('/build.log') or name.endswith('/build.log.xz'))]
        assert len(logs) == 1 and 'shared_scene_tests.cpp' in raw(logs[0]).decode()
        contexts = data(f'compile-context-{platform}.json')
        assert len(contexts) == 2 and all('modules/rgn-engine/internal' in r['command'].replace('\\', '/') for r in contexts)
    assert q['windows']['inputs'] == q['linux']['inputs'] and q['windows']['cases'] == q['linux']['cases']
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 16 and len(formats) == 8
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert row in [{**v, 'phase': row['phase']} for v in data(row['phase'] + '/results.json')]
        assert any(f['passed'] and f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
    assert data('initial-windows/command.json')['returncode'] != 0
    assert data('initial-linux/command.json')['returncode'] != 0 and data('initial-linux-cancel.json')['pid'] == 768
    assert data('smoke-windows/command.json')['returncode'] == 0
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('native.csv'))
    assert render['png_sha256'] == sha((report / 'native.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('native.csv').decode())))
    assert table[0] == ['Category', 'Groups', 'Bodies checked', 'Published bodies', 'Live Updates']
    assert [r[1:] for r in table[1:]] == [['24', '72', '72' if i == 0 else '0',
                                         '24' if i == 0 else '0'] for i in range(5)]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] and not storage['overrun']
    assert not storage['linux']['present']
    print('PASS: 11 direct CTests/OS, exact history/layout/work, 120 joint forecasts/360 native responses, 24 group publications/96 refusals and 16 qualified reviews.')


if __name__ == '__main__':
    main()
