"""Verify the retained replay extraction evidence without a checkout scan/build."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import re
import sys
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
        for name, entry in index['files'].items():
            value = stream.extractfile(entry['member']).read()
            assert len(value) == entry['bytes'] and sha(value) == entry['sha256'], name
            files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(name):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',
                               raw(name).decode().replace('\r\n', '\n'), re.S))

    q, plan = data('qualification.json'), data('plan.json')
    assert len(plan['paths']) == 6 and not plan['wiring']
    expected = {'rgn.lab-physics-branch'} | {f'rgn.lab-shared-scene-{c}' for c in range(5)}
    for platform in ('windows', 'linux'):
        before = outputs(f'baseline-{platform}/native.log')
        after = outputs(f'final-{platform}/native.log')
        assert set(before) == set(after) == expected
        for phase in ('baseline', 'final'):
            assert data(f'{phase}-{platform}/command.json')['returncode'] == 0
            assert raw(f'{phase}-{platform}/native.log').decode().count('Test Passed.') == 6
            reports = [n for n in files if n.startswith(f'{phase}-{platform}/development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert regression['passed'] and len(regression['selected_tests']) == 6
            assert set(regression['scopes']) == {'lab-physics-branch', 'lab-shared-scene'}
            assert all(s['passed'] for s in regression['stages'])
        builds = [n.removesuffix('.xz') for n in files if n.startswith(f'final-{platform}/development/')
                  and n.removesuffix('.xz').endswith('/build.log')]
        assert len(builds) == 1 and 'shared_scene_tests.cpp' in raw(builds[0]).decode()
        if platform == 'linux':
            assert 'jolt_branch.cpp' in raw(builds[0]).decode()
        else:
            # The production library completed before the candidate's later
            # fixture compilation error; final links use those same inputs.
            candidates = [n.removesuffix('.xz') for n in files if n.startswith('candidate-windows/development/')
                          and n.removesuffix('.xz').endswith('/build.log')]
            assert len(candidates) == 1 and 'jolt_branch.cpp' in raw(candidates[0]).decode()
            assert 'rgn.lab-physics-branch.exe' in raw(builds[0]).decode()
            candidate_inputs = data('candidate-windows/inputs.json')
            final_inputs = data('final-windows/inputs.json')
            for name in candidate_inputs:
                if name.startswith('test/lab/src/') or name.endswith('shared_scene/capture.h'):
                    assert candidate_inputs[name] == final_inputs[name]
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and set(inputs) == set(plan['paths'])
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        baseline = data(f'baseline-{platform}/inputs.json')
        assert len(baseline) == 4
        for name, digest in baseline.items():
            assert sha(raw(f'baseline-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        for name, marker in (
            ('test/lab/src/physics/jolt_branch.h', b'    // Registration outlives retained shape refs'),
            ('test/lab/tests/support/shared_scene/capture.h', b'    test_runtime::JoltRuntimeLease runtime_;'),
        ):
            old = raw(f'baseline-{platform}/source/{name}').replace(b'\r\n', b'\n')
            new = raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')
            assert old.split(marker)[1] == new.split(marker)[1]
        records = []
        for name, value in after.items():
            stable = '\n'.join(line for line in value.splitlines() if not line.startswith('closed_replay_contract '))
            assert stable == before[name].rstrip('\n'), name
            assert q[platform]['old'][name] == {'lines': len(before[name].splitlines()), 'sha256': sha(before[name].encode())}
            records += [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                        for line in value.splitlines() if line.startswith('closed_replay_contract ')]
        assert records == q[platform]['cases'] and len(records) == 24
        assert sum(r['lines'] for r in q[platform]['old'].values()) == 23171
        single = [r for r in records if r['implementation'] == 0]
        joint = [r for r in records if r['implementation'] == 1]
        assert len(single) == 6 and len(joint) == 18
        assert {r['category'] for r in single} == {0} and {r['category'] for r in joint} == {0, 3, 4}
        assert {r['variant'] for r in single} == {0, 4, 8, 12, 16, 20}
        assert all(r['operations'] == 6 for r in records)
        # Navigation outcomes and quotas stay qualified by the unchanged actual
        # assertions and stdout; require the complete retained Ground journeys.
        ground = []
        for name, value in after.items():
            ground += [{k: float(v) if k in ('speed', 'goal_error') else int(v)
                        for k, v in re.findall(r'(\w+)=([^ ]+)', line)}
                       for line in value.splitlines() if line.startswith('service_dynamic_journey ')]
        done = [r for r in ground if r['category'] >= 5 and r['finish'] == 0]
        assert len(done) == 30 and sum(r['members'] for r in done) == 60
        assert max(r['work'] for r in done) == 1276 and all(r['speed'] == 0 for r in done)
    assert q['windows']['inputs'] == q['linux']['inputs']
    assert q['windows']['cases'] == q['linux']['cases']
    additional = data('baseline-additional-git.json')
    assert additional['head'].startswith(plan['parent'])
    assert additional['lf_sha256'] == sha(raw('reference-additional/' + additional['source']).replace(b'\r\n', b'\n'))
    assert data('baseline-additional.json')[additional['source']] == additional['lf_sha256']
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 12 and len(formats) == 6
    assert {(r['source'], r['mode']) for r in reviews} == {(s, m) for s in plan['paths'] for m in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any({**r, 'phase': row['phase']} == row for r in data(row['phase'] + '/results.json'))
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert any(r['returncode'] for r in data('review-initial/results.json'))
    assert data('candidate-windows/command.json')['returncode'] != 0
    retirement = data('retirement.json')
    assert retirement[0]['returncode'] == 0 and len(retirement[0]['stdout'].splitlines()) == 3
    assert retirement[1]['returncode'] == 1 and retirement[1]['stdout'] == ''
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('replay.csv'))
    assert render['png_sha256'] == sha((report / 'replay.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('replay.csv').decode())))
    assert list(map(int, table[1][1:])) == [3, 6, 6, 0]
    assert list(map(int, table[2][1:])) == [5, 18, 6, 0]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] == 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    if '--before-retirement' in sys.argv:
        assert not storage['windows_retired'] and Path(storage['scratch']).is_dir()
        print('Evidence verified; exact owned Windows scratch still pending retirement.')
        return
    assert storage['windows_retired'] and not Path(storage['scratch']).exists()
    print('PASS: six CTests before/after per OS, 23171 exact lines, 24 shared-suite cases, 12 reviews, retired binder, verified storage.')


if __name__ == '__main__':
    main()
