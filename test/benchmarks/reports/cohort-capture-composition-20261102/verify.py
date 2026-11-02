"""Verify retained capture/read-set evidence without rebuilding or opening unrelated files."""
from pathlib import Path
import hashlib
import json
import lzma
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'archive.json').read_text(encoding='utf-8'))
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
    files = {}
    with tarfile.open(archive, 'r:xz') as stream:
        for name, item in index['files'].items():
            raw = stream.extractfile(item['member']).read()
            assert len(raw) == item['bytes'] and sha(raw) == item['sha256']
            files[name] = raw

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(name):
        text = raw(name).decode().replace('\r\n', '\n')
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text, re.S))

    for phase in ('initial', 'final'):
        q = data('qualification-' + phase + '.json')
        for platform in ('windows', 'linux'):
            before = outputs(f'reference/repaired-{platform}/native.log')
            after = outputs(f'{phase}-{platform}/native.log')
            assert len(after) == 11 and set(after) == set(q[platform]['old'])
            log = raw(f'{phase}-{platform}/native.log').decode()
            assert log.count('Test Passed.') == 11
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            for name, value in after.items():
                stable = '\n'.join(line for line in value.splitlines() if not line.startswith('cohort_capture_'))
                assert stable == before[name].rstrip('\n')
                assert sha(before[name].encode()) == q[platform]['old'][name]['sha256']
                assert len(before[name].splitlines()) == q[platform]['old'][name]['lines']
            for category in range(5):
                value = after[f'rgn.lab-shared-scene-{category}']
                assert f'cohort_capture_script category={category} cases=18 adapters=2 work_per_case=1' in value
                cases = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                         for line in value.splitlines() if line.startswith('cohort_capture_jolt ')]
                assert cases == q[platform]['cases'][str(category)] and len(cases) == 24
                assert {r['variant'] for r in cases} == set(range(24))
                for row in cases:
                    assert row['category'] == category and row['bodies'] == 3 and row['work'] == 1
                    assert row['queries'] == (6, 5, 3, 3, 3)[category] and row['updates'] == 0
            assert q[platform]['scripted_cases'] == 90 and q[platform]['real_cases'] == 120
            assert q[platform]['capture_credits'] == 210
            inputs = data(f'{phase}-{platform}/inputs.json')
            assert inputs == q[platform]['inputs'] and len(inputs) == 5
            for name, digest in inputs.items():
                assert sha(raw(f'{phase}-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        assert q['windows']['inputs'] == q['linux']['inputs']
    reviews = data('review-final/results.json')
    formats = data('format.json')
    assert len(reviews) == 10 and len(formats) == 5
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any(f['passed'] and f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
    assert len(data('review-initial/results.json')) == 10
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('captures.csv'))
    assert render['png_sha256'] == sha((report / 'captures.png').read_bytes())
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files)
    assert storage['logical_bytes'] == sum(map(len, files.values())) <= storage['planned_scratch_bytes']
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: 11 direct CTests/OS, exact legacy outputs, 90 scripted/120 Jolt capture cases per OS, ten qualified reviews.')


if __name__ == '__main__':
    main()
