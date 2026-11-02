"""Verify retained source/application qualification without rebuilding."""
from pathlib import Path
import hashlib
import json
import lzma
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def stable(value):
    lines, sizes = [], []
    for line in value.splitlines():
        if line.startswith('cohort_application_'):
            continue
        if line.startswith('shared_scene_capture '):
            sizes.append(int(re.search(r'metadata_bytes=(\d+)', line)[1]))
            line = re.sub(r'metadata_bytes=\d+', 'metadata_bytes=owned fixture extent', line)
        lines.append(line)
    return '\n'.join(lines), sizes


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

    for phase, count in [('initial', 11), ('final', 5)]:
        q = data('qualification-' + phase + '.json')
        for platform in ('windows', 'linux'):
            before = outputs(f'reference/final-{platform}/native.log')
            after = outputs(f'{phase}-{platform}/native.log')
            assert len(after) == count and set(after) == set(q[platform]['old'])
            assert raw(f'{phase}-{platform}/native.log').decode().count('Test Passed.') == count
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            for name, value in after.items():
                a, sa = stable(before[name])
                b, sb = stable(value)
                assert a == b and sha(a.encode()) == q[platform]['old'][name]['stable_sha256']
                assert sha(before[name].encode()) == q[platform]['old'][name]['sha256']
                assert len(before[name].splitlines()) == q[platform]['old'][name]['lines']
                if sa:
                    assert len(sa) == len(sb) == 24 and set(sa) == {6560} and set(sb) == {6912}
                    assert q[platform]['fixture_sizes'][name] == {'before': 6560, 'after': 6912, 'delta': 352}
            for category in range(5):
                value = after[f'rgn.lab-shared-scene-{category}']
                assert f'cohort_application_script category={category} cases=18 adapters=2' in value
                rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                        for line in value.splitlines() if line.startswith('cohort_application_jolt ')]
                assert rows == q[platform]['cases'][str(category)] and len(rows) == 24
                assert {r['variant'] for r in rows} == set(range(24))
                for r in rows:
                    assert r['category'] == category and r['bodies'] == 3 and r['duplicate_refused'] == 1
                    assert r['work'] == (2, 2, 1, 2, 0)[category] and r['updates'] == (1 if category == 0 else 0)
            assert q[platform]['scripted_cases'] == 90 and q[platform]['real_cases'] == 120
            assert q[platform]['updates'] == 24 and q[platform]['refusals_without_update'] == 96
            assert sum(r['work'] for rows in q[platform]['cases'].values() for r in rows) == 168
            assert q[platform]['capture_credits'] == 360 and q[platform]['duplicate_refusals'] == 120
            inputs = data(f'{phase}-{platform}/inputs.json')
            assert inputs == q[platform]['inputs'] and len(inputs) == 6
            for name, digest in inputs.items():
                assert sha(raw(f'{phase}-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
            logs = [n.removesuffix('.xz') for n in files
                    if n.startswith(f'{phase}-{platform}/development/')
                    and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
            assert len(logs) == 1 and 'shared_scene_tests.cpp' in raw(logs[0]).decode()
            if phase == 'initial':
                assert 'world_attempt.cpp' in raw(logs[0]).decode()
        assert q['windows']['inputs'] == q['linux']['inputs']
    initial = data('qualification-initial.json')
    changed = {n for n in q['windows']['inputs'] if q['windows']['inputs'][n] != initial['windows']['inputs'][n]}
    assert changed == {'test/lab/tests/support/jolt_cohort_observation_contract.h',
                       'test/lab/tests/support/cohort_capture_contract.h'}
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 12 and len(formats) == 6
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert row in [{**v, 'phase': row['phase']} for v in data(row['phase'] + '/results.json')]
        assert any(f['passed'] and f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
    assert len(data('review-initial/results.json')) == 12 and len(data('review-final/results.json')) == 4
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('application.csv'))
    assert render['png_sha256'] == sha((report / 'application.png').read_bytes())
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] and not storage['overrun']
    assert not storage['linux']['present']
    print('PASS: 11 initial/5 final direct CTests per OS, 90 script/120 Jolt cases, 24 Updates/96 no-Update refusals, 12 qualified reviews; admitted fixture +352 B only.')


if __name__ == '__main__':
    main()
