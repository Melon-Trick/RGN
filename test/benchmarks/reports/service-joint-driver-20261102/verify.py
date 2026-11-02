"""Verify retained joint-driver evidence without building or scanning the checkout."""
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


def stable(value):
    return '\n'.join(line for line in value.splitlines()
                     if not line.startswith(('shared_scene_fitting ', 'service_journey_fit '))
                     and not (line.startswith(('service_dynamic_journey ', 'service_journey_trace ', 'service_journey_limits '))
                              and int(re.search(r'category=(\d+)', line)[1]) >= 5))


def traces(value):
    grouped = {}
    for row in records(value, 'service_journey_trace '):
        grouped.setdefault((row['category'], row['variant']), []).append(row)
    return grouped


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
    assert len(plan['paths']) == 5 and not plan['wiring']
    expected_names = {f'rgn.lab-shared-scene-{c}' for c in range(5)}
    for platform in ('windows', 'linux'):
        before = outputs(f'reference/{platform}.log')
        after = outputs(f'final-{platform}/native.log')
        assert set(before) == set(after) == expected_names
        assert data(f'final-{platform}/command.json')['returncode'] == 0
        assert raw(f'final-{platform}/native.log').decode().count('Test Passed.') == 5
        reports = [n for n in files if n.startswith(f'final-{platform}/development/') and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['passed'] and len(regression['selected_tests']) == 5
        assert regression['scopes'] == ['lab-shared-scene'] and all(s['passed'] for s in regression['stages'])
        builds = [n.removesuffix('.xz') for n in files if n.startswith(f'final-{platform}/development/')
                  and n.removesuffix('.xz').endswith('/build.log')]
        assert len(builds) == 1 and 'shared_scene_tests.cpp' in raw(builds[0]).decode()
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and set(inputs) == set(plan['paths'])
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        ground, fits, regressions, refused = [], [], [], []
        for c in range(5):
            name = f'rgn.lab-shared-scene-{c}'
            assert stable(before[name]) == stable(after[name]), name
            assert q[platform]['old'][name] == {'lines': len(stable(before[name]).splitlines()), 'sha256': sha(stable(before[name]).encode())}
            previous, current = traces(before[name]), traces(after[name])
            for key, rows in previous.items():
                assert current[key][:len(rows)] == rows, key
            rows = records(after[name], 'service_dynamic_journey ')
            assert rows == q[platform]['journeys'][str(c)]
            for old in records(before[name], 'service_dynamic_journey '):
                if old['finish'] == 0:
                    assert old in rows
                elif old['finish'] == 1:
                    refused.append(old)
            assert q[platform]['traces'][str(c)] == {
                'rows': sum(map(len, current.values())),
                'sha256': sha(json.dumps(records(after[name], 'service_journey_trace '), sort_keys=True, separators=(',', ':')).encode())}
            assert {r['finish'] for r in rows} <= {0, 3}
            for category in (c, c + 5):
                done = [r for r in rows if r['category'] == category and r['finish'] == 0]
                assert len(done) == 6 and {r['variant'] for r in done} == {0, 4, 8, 12, 16, 20}
                for row in done:
                    fault = int(c in (2, 3))
                    extra = row['predictions'] - row['applied'] - fault
                    assert extra >= 0 and row['speed'] == row['cause'] == 0 and row['goal_error'] <= .25
                    assert 0 < row['applied'] == row['claimed'] <= 256 and row['work'] <= 2305
                    assert row['refusals'] == row['continuations'] == fault
                    assert row['work'] == 1 + 9 * row['applied'] + 2 * extra + (7 if c == 2 else 8 if c == 3 else 0)
                if category >= 5:
                    ground.extend(done)
            checks = records(after[name], 'shared_scene_fitting ')
            assert checks == q[platform]['fitting'][str(c)] and len(checks) == 6
            for check in checks:
                assert check['category'] == c and check['updates'] == int(c == 0)
                assert 0 < check['work'] <= 32 and (c != 2 or check['work'] == 4)
            regressions.extend(checks)
            probes = records(after[name], 'service_journey_fit ')
            assert probes == q[platform]['fits'][str(c)]
            assert all(p['category'] in (5, 6) and p['fits'] > 0 and p['work'] <= 2305 for p in probes)
            fits.extend(probes)
        assert sum(r['lines'] for r in q[platform]['old'].values()) == 7352
        assert len(refused) == 6 and all(r['cause'] == 4 for r in refused)
        assert len(ground) == 30 and sum(r['members'] for r in ground) == 60
        assert sum(r['applied'] for r in ground) == 1626 and sum(r['predictions'] for r in ground) == 2724
        assert sum(r['claimed'] * r['members'] for r in ground) == 3356
        assert sum(r['contacts'] for r in ground) == 98 and max(r['work'] for r in ground) == 1276
        assert len(regressions) == 30 and len(fits) == 26
        assert sum(r['fits'] for r in fits) == 34 and sum(r['reused'] for r in fits) == 934
    for key in ('inputs', 'journeys', 'traces', 'fitting', 'fits'):
        assert q['windows'][key] == q['linux'][key]
    assert data('prototype-windows/command.json')['returncode'] != 0
    assert 'each joint fit integration charged before worker writes' in raw('prototype-windows/native.log').decode()
    final, prefix_rows = outputs('final-windows/native.log'), 0
    for name, value in outputs('prototype-windows/native.log').items():
        now = traces(final[name])
        for key, rows in traces(value).items():
            assert now[key][:len(rows)] == rows, key
            prefix_rows += len(rows)
    assert prefix_rows == q['prototype_trace_prefix_rows'] == 7997
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 10 and len(formats) == 5
    assert {(r['source'], r['mode']) for r in reviews} == {(s, m) for s in plan['paths'] for m in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert any(r['returncode'] for r in data('review-initial/results.json'))
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('ground.csv'))
    assert render['png_sha256'] == sha((report / 'ground.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('ground.csv').decode())))
    for c in range(5):
        done = [r for r in q['windows']['journeys'][str(c)] if r['category'] >= 5 and r['finish'] == 0]
        assert table[c + 1][1] == '6 / 6'
        assert list(map(int, table[c + 1][2:])) == [sum(r['members'] for r in done), sum(r['applied'] for r in done), max(r['work'] for r in done)]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] == 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    if '--before-retirement' in sys.argv:
        assert not storage['windows_retired'] and Path(storage['scratch']).is_dir()
        print('Evidence verified; exact owned Windows scratch still pending retirement.')
        return
    assert storage['windows_retired'] and not Path(storage['scratch']).exists()
    print('PASS: five CTests/OS, 30/30 Ground journeys, 60 bodies, exact history/prototype prefixes, 30 phase tests, 10 reviews, verified storage.')


if __name__ == '__main__':
    main()
