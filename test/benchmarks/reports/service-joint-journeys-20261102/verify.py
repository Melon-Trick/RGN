"""Verify the bounded retained evidence; no build or repository-wide scan."""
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
    floating = {'goal_error', 'speed', 'scale', 'x', 'y', 'z', 'vx', 'vy', 'vz', 'gx', 'gy', 'gz'}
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
        for name, item in index['files'].items():
            value = stream.extractfile(item['member']).read()
            assert len(value) == item['bytes'] and sha(value) == item['sha256'], name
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
    for platform in ('windows', 'linux'):
        before = outputs(f'reference/legacy-{platform}.log')
        latest = outputs(f'reference/{platform}.log')
        assert all(before[key] == value for key, value in latest.items())
        before.update(latest)
        after = outputs(f'final-{platform}/native.log')
        assert len(after) == 16 and len(set(before) & set(after)) == 15
        assert data(f'final-{platform}/command.json')['returncode'] == 0
        assert raw(f'final-{platform}/native.log').decode().count('Test Passed.') == 16
        reports = [n for n in files if n.startswith(f'final-{platform}/development/')
                   and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['passed'] and len(regression['selected_tests']) == 16
        assert set(regression['scopes']) == {'service-destination', 'lab-shared-scene',
                                             'lab-physical-cohort', 'lab-agent-body'}
        assert all(s['passed'] for s in regression['stages'])
        builds = [n.removesuffix('.xz') for n in files
                  if n.startswith(f'final-{platform}/development/')
                  and n.removesuffix('.xz').endswith('/build.log')]
        assert len(builds) == 1
        assert all(s in raw(builds[0]).decode() for s in ('shared_scene_tests.cpp', 'service_cohort.cpp'))
        for name, expected in q[platform]['old'].items():
            stable = '\n'.join(line for line in after[name].splitlines()
                               if not line.startswith(('service_dynamic_journey ', 'service_journey_trace ',
                                                       'bounded_velocity_preference ', 'service_journey_refusal ')))
            assert stable == before[name].rstrip('\n'), name
            assert expected == {'lines': len(before[name].splitlines()), 'sha256': sha(before[name].encode())}
        assert sum(x['lines'] for x in q[platform]['old'].values()) == 14013
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and set(inputs) == set(plan['paths'])
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        final_rows = []
        for category in range(5):
            text = after[f'rgn.lab-shared-scene-{category}']
            rows = records(text, 'service_dynamic_journey ')
            trace = records(text, 'service_journey_trace ')
            numeric = records(text, 'bounded_velocity_preference ')
            assert rows == q[platform]['journeys'][str(category)]
            assert numeric == q[platform]['numeric'][str(category)] and len(numeric) == 6
            assert all(r['passed'] == 1 for r in numeric)
            assert q[platform]['traces'][str(category)] == {
                'rows': len(trace), 'sha256': sha(json.dumps(trace, sort_keys=True, separators=(',', ':')).encode())}
            complete = [r for r in rows if r['finish'] == 0]
            refused = [r for r in rows if r['finish'] != 0]
            assert {r['variant'] for r in complete} == {0, 4, 8, 12, 16, 20}
            assert len(complete) == 6 and len(refused) == (6 if category in (2, 3) else 0)
            for row in complete:
                faults = int(category in (2, 3))
                assert row['category'] == category and row['members'] == (1 if category == 0 else 2 if category == 4 else 3)
                assert row['speed'] == row['cause'] == 0 and row['goal_error'] <= .25
                assert 0 < row['applied'] == row['claimed'] <= 256 and row['work'] <= 2305
                assert row['predictions'] == row['applied'] + faults
                assert row['refusals'] == row['continuations'] == faults
                assert row['work'] == 1 + 9 * row['applied'] + (7 if category == 2 else 8 if category == 3 else 0)
            for row in refused:
                assert row['finish'] == 3 and row['speed'] > 0 and row['applied'] > 0
                assert row['refusals'] == 1 and row['continuations'] == 0
                assert row['refusal_kind'] == (1 if category == 2 else 2)
                assert row['cause'] == (0 if category == 2 else 6)
            assert len(trace) == sum(r['applied'] * r['members'] for r in complete)
            final_rows.extend(complete)
        assert len(final_rows) == 30 and sum(r['members'] for r in final_rows) == 72
        assert sum(r['applied'] for r in final_rows) == 2510
        assert sum(r['predictions'] for r in final_rows) == 2522
        assert sum(r['claimed'] * r['members'] for r in final_rows) == 6180
        assert sum(r['contacts'] for r in final_rows) == 152
    for key in ('inputs', 'journeys', 'traces', 'numeric'):
        assert q['windows'][key] == q['linux'][key]
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 10 and len(formats) == 5
    assert {(r['source'], r['mode']) for r in reviews} == {(s, m) for s in plan['paths'] for m in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']]
        assert any({**r, 'phase': row['phase']} == row for r in data(row['phase'] + '/results.json'))
        assert any(r['source'] == row['source'] and r['lf_sha256'] == row['lf_sha256'] and r['passed'] for r in formats)
    assert any(r['returncode'] for r in data('review-initial/results.json'))
    assert data('recovered-windows/command.json')['returncode'] != 0
    assert data('resumed-windows/command.json')['returncode'] != 0
    assert data('resume-fixed-windows/command.json')['returncode'] != 0
    diagnostic = outputs('diagnostic-windows/native.log')
    failures = [r for c in range(5) for r in records(diagnostic[f'rgn.lab-shared-scene-{c}'], 'service_dynamic_journey ') if r['finish'] != 0]
    assert len(failures) == 18 and all(r['finish'] == 1 for r in failures)
    render = data('render.json')
    assert render['returncode'] == 0 and render['csv_sha256'] == sha(raw('journeys.csv'))
    assert render['png_sha256'] == sha((report / 'journeys.png').read_bytes())
    table = list(csv.reader(io.StringIO(raw('journeys.csv').decode())))
    for c in range(5):
        rows = [r for r in q['windows']['journeys'][str(c)] if r['finish'] == 0]
        assert list(map(int, table[c + 1][1:])) == [6, sum(r['members'] for r in rows), sum(r['refusals'] for r in rows), sum(r['applied'] for r in rows)]
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values()))
    assert storage['logical_bytes'] <= storage['planned_scratch_bytes'] == 16777216
    assert not storage['overrun'] and not storage['linux']['present']
    if '--before-retirement' in sys.argv:
        assert not storage['windows_retired'] and Path(storage['scratch']).is_dir()
        print('Evidence verified; exact owned Windows scratch still pending retirement.')
        return
    assert storage['windows_retired'] and not Path(storage['scratch']).exists()
    print('PASS: 16 direct CTests/OS, 14013 exact historical lines, 30 journeys/72 bodies, explicit refusals/continuation, 10 reviews, archived storage.')


if __name__ == '__main__':
    main()
