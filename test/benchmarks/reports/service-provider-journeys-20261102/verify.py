"""Verify provider-substitution evidence, including unresolved Ground outcomes."""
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


def records(text, prefix):
    floating = {'violation', 'goal_error', 'speed', 'scale', 'x', 'y', 'z', 'vx', 'vy', 'vz', 'gx', 'gy', 'gz'}
    return [{k: float(v) if k in floating else int(v)
             for k, v in re.findall(r'(\w+)=([^ ]+)', line)}
            for line in text.splitlines() if line.startswith(prefix)]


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
    assert len(plan['paths']) == 3 and not plan['wiring']
    expected_names = {f'rgn.lab-shared-scene-{c}' for c in range(5)}
    for platform in ('windows', 'linux'):
        before = outputs(f'reference/{platform}.log')
        after = outputs(f'retained-{platform}/native.log')
        assert set(after) == expected_names
        assert data(f'retained-{platform}/command.json')['returncode'] == 0
        assert raw(f'retained-{platform}/native.log').decode().count('Test Passed.') == 5
        reports = [n for n in files if n.startswith(f'retained-{platform}/development/') and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['passed'] and len(regression['selected_tests']) == 5
        assert regression['scopes'] == ['lab-shared-scene'] and all(s['passed'] for s in regression['stages'])
        builds = [n.removesuffix('.xz') for n in files if n.startswith(f'retained-{platform}/development/')
                  and n.removesuffix('.xz').endswith('/build.log')]
        assert len(builds) == 1 and 'shared_scene_tests.cpp' in raw(builds[0]).decode()
        assert data(f'qualified-{platform}/command.json')['returncode'] != 0
        inputs = data(f'retained-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and set(inputs) == set(plan['paths'])
        for name, digest in inputs.items():
            assert sha(raw(f'retained-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        terminal, arrivals, limits = [], [], []
        for c in range(5):
            name = f'rgn.lab-shared-scene-{c}'
            stable = '\n'.join(line for line in after[name].splitlines()
                               if not (line.startswith(('service_dynamic_journey ', 'service_journey_trace ', 'service_journey_limits '))
                                       and int(re.search(r'category=(\d+)', line).group(1)) >= 5))
            assert stable == before[name].rstrip('\n'), name
            assert q[platform]['old'][name] == {'lines': len(before[name].splitlines()), 'sha256': sha(before[name].encode())}
            rows = [r for r in records(after[name], 'service_dynamic_journey ') if r['category'] >= 5]
            numeric = [r for r in records(after[name], 'service_journey_limits ') if r['category'] >= 5]
            trace = [r for r in records(after[name], 'service_journey_trace ') if r['category'] >= 5]
            assert q[platform]['ground'][str(c)] == {'rows': rows, 'limits': numeric}
            assert q[platform]['traces'][str(c)] == {
                'rows': len(trace), 'sha256': sha(json.dumps(trace, sort_keys=True, separators=(',', ':')).encode())}
            final = [r for r in rows if r['finish'] != 3]
            done = [r for r in final if r['finish'] == 0]
            incomplete = [r for r in final if r['finish'] == 1]
            faults = [r for r in rows if r['finish'] == 3]
            assert len(final) == 6 and {r['variant'] for r in final} == {0, 4, 8, 12, 16, 20}
            assert len(done) == (4 if c == 0 else 2 if c == 1 else 6)
            assert len(numeric) == len(incomplete) == (2 if c == 0 else 4 if c == 1 else 0)
            assert len(faults) == (6 if c in (2, 3) else 0)
            for row in final:
                n = 1 if c == 0 else 3 if c == 1 else 2
                fault = int(c in (2, 3))
                assert row['members'] == n and row['category'] == c + 5
                assert 0 < row['applied'] == row['claimed'] < 256 and row['work'] <= 2305
                assert row['refusals'] == row['continuations'] == fault
                assert row['predictions'] == row['applied'] + fault + int(row['finish'] == 1)
                if row['finish'] == 0:
                    assert row['speed'] == row['cause'] == 0 and row['goal_error'] <= .25
                else:
                    assert row['cause'] == 4 and row['speed'] > 0 and row['continuations'] == 0
                    assert any(r['variant'] == row['variant'] and r['violation'] > 0 for r in numeric)
            for row in faults:
                assert row['refusal_kind'] == (1 if c == 2 else 2)
                assert row['cause'] == (0 if c == 2 else 6) and row['refusals'] == 1
                assert row['continuations'] == 0 and row['speed'] > 0
            assert len(trace) == sum(r['applied'] * r['members'] for r in final)
            terminal.extend(final)
            arrivals.extend(done)
            limits.extend(numeric)
        assert sum(r['lines'] for r in q[platform]['old'].values()) == 7352
        assert len(terminal) == 30 and len(arrivals) == 24 and len(limits) == 6
        assert sum(r['members'] for r in arrivals) == 46
        assert sum(r['applied'] for r in terminal) == 1320
        assert sum(r['predictions'] for r in terminal) == 1338
        assert sum(r['claimed'] * r['members'] for r in terminal) == 2590
        assert sum(r['contacts'] for r in terminal) == 96
    for key in ('inputs', 'ground', 'traces'):
        assert q['windows'][key] == q['linux'][key]
    reviews, formats = data('review-retained/results.json'), data('format.json')
    assert len(reviews) == 6 and len(formats) == 3
    assert {(r['source'], r['mode']) for r in reviews} == {(s, m) for s in plan['paths'] for m in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert any(r['returncode'] for r in data('review-initial/results.json'))
    assert any(r['returncode'] for r in data('review-qualified/results.json'))
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('ground.csv'))
    assert render['png_sha256'] == sha((report / 'ground.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('ground.csv').decode())))
    for c in range(5):
        final = [r for r in q['windows']['ground'][str(c)]['rows'] if r['finish'] != 3]
        done = [r for r in final if r['finish'] == 0]
        assert table[c + 1][1] == f'{len(done)} / 6'
        assert list(map(int, table[c + 1][2:])) == [sum(r['members'] for r in done), sum(r['finish'] == 1 for r in final), sum(r['applied'] for r in final)]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] == 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    if '--before-retirement' in sys.argv:
        assert not storage['windows_retired'] and Path(storage['scratch']).is_dir()
        print('Evidence verified; exact owned Windows scratch still pending retirement.')
        return
    assert storage['windows_retired'] and not Path(storage['scratch']).exists()
    print('PASS: five CTests/OS, 7352 exact old lines, 24/30 Ground arrivals, six measured refusals, six reviews, verified storage.')


if __name__ == '__main__':
    main()
