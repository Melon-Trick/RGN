"""Verify retained driver extraction evidence without building or scanning the checkout."""
from pathlib import Path
import csv, hashlib, io, json, lzma, re, sys, tarfile


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2])
        files = {p.relative_to(owner).as_posix(): p.read_bytes() for p in owner.rglob('*') if p.is_file()}
    else:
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

    def outputs(phase, platform):
        log = raw(f'{phase}-{platform}/native.log').decode().replace('\r\n', '\n')
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', log, re.S))

    def records(values, prefix):
        return [dict(re.findall(r'(\w+)=([^ ]+)', line))
                for value in values.values() for line in value.splitlines() if line.startswith(prefix)]

    plan = data('plan.json')
    assert len(plan['paths']) == 4 and len(plan['retired']) == 1 and not plan['wiring']
    assert plan['report'] == 'test/benchmarks/reports/' + report.name
    expected = {f'rgn.lab-shared-scene-{i}' for i in range(5)}
    result = {}
    for platform in ('windows', 'linux'):
        before, after = outputs('baseline', platform), outputs('candidate', platform)
        assert set(before) == set(after) == expected
        for phase in ('baseline', 'candidate'):
            prefix = f'{phase}-{platform}/'
            assert data(prefix + 'command.json')['returncode'] == 0
            assert raw(prefix + 'native.log').decode().count('Test Passed.') == 5
            names = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(names) == 1
            regression = data(names[0])
            assert regression['passed'] and set(regression['selected_tests']) == expected
            assert regression['scopes'] == ['lab-shared-scene'] and all(s['passed'] for s in regression['stages'])
            assert data(prefix + 'component-artifacts.json') == []
            inputs = data(prefix + 'inputs.json')
            names = set(plan['paths']) if phase == 'candidate' else set(plan['paths'][1:] + plan['retired'])
            assert set(inputs) == names
            for name, digest in inputs.items():
                assert sha(raw(prefix + 'source/' + name).replace(b'\r\n', b'\n')) == digest, name
        for name in expected:
            retained = '\n'.join(v for v in after[name].splitlines() if not v.startswith('native_cohort_driver '))
            assert retained == '\n'.join(before[name].splitlines()), name
        assert sum(len(v.splitlines()) for v in before.values()) == 10890
        cases = [{k: int(v) for k, v in row.items()} for row in records(after, 'native_cohort_driver ')]
        assert len(cases) == 30
        assert {(r['category'], r['variant']) for r in cases} == {(c, v) for c in range(5) for v in (0, 4, 8, 12, 16, 20)}
        for r in cases:
            c = r['category']
            assert r['model_work'] == [1, 1, 0, 3, 2][c]
            assert r['parent_work'] == [7, 5, 3, 9, 6][c]
            assert r['evaluations'] == [1, 1, 0, 3, 1][c]
            assert r['reused'] == [1, 1, 0, 0, 0][c]
            assert r['source_updates'] == (1 if c == 0 else 0) and r['released'] == 1
        journeys = records(after, 'service_dynamic_journey ')
        ground = [r for r in journeys if int(r['category']) >= 5 and r['finish'] == '0']
        volume = [r for r in journeys if int(r['category']) < 5 and r['finish'] == '0']
        assert len(ground) == len(volume) == 30 and sum(int(r['members']) for r in ground) == 60
        assert max(int(r['work']) for r in ground) == 1276 and max(int(r['work']) for r in volume) == 963
        assert all(float(r['speed']) == 0 for r in ground + volume)
        captures = records(after, 'shared_scene_capture ')
        assert len(captures) == 120 and {int(r['metadata_bytes']) for r in captures} == {6912}
        build_names = [n.removesuffix('.xz') for n in files if n.startswith(f'candidate-{platform}/development/') and n.removesuffix('.xz').endswith('/build.log')]
        assert len(build_names) == 1 and b'Building CXX object' in raw(build_names[0]) and b'shared_scene_tests.cpp' in raw(build_names[0])
        result[platform] = dict(inputs=data(f'candidate-{platform}/inputs.json'), old_lines=10890,
                                cases=cases, ground_arrivals=30, ground_bodies=60, volume_arrivals=30,
                                ground_max_work=1276, volume_max_work=963, metadata_bytes=6912,
                                stdout={name: sha(value.encode()) for name, value in after.items()})
    assert result['windows']['inputs'] == result['linux']['inputs']
    assert result['windows']['cases'] == result['linux']['cases']
    reviews, formats = data('review-qualified.json'), data('format-draft.json')
    assert len(reviews) == 8 and len(formats) == 4
    assert {(r['source'], r['mode']) for r in reviews} == {(n, m) for n in plan['paths'] for m in ('strict', 'cognitive')}
    for r in reviews:
        assert r['returncode'] == 0 and r['lf_sha256'] == result['windows']['inputs'][r['source']]
        assert any({**v, 'phase': r['phase']} == r for v in data(r['phase'] + '/results.json'))
        assert any(f['source'] == r['source'] and f['lf_sha256'] == r['lf_sha256'] and f['passed'] for f in formats)
    source = raw('candidate-windows/source/' + plan['paths'][0])
    assert b'Service' not in source and b'IMotionDriverRollout' in source and b'overflow_error' in source
    assert b'!valid() || !lastRequest_' in source and b'work == std::numeric_limits<std::size_t>::max()' in source
    assert data('render-linux.json')['returncode'] == 0
    metrics = list(csv.DictReader(io.StringIO(raw('metrics.csv').decode())))
    assert len(metrics) == 5
    for c, row in enumerate(metrics):
        observed = next(r for r in result['windows']['cases'] if r['category'] == c)
        assert int(row['Modele']) == observed['model_work'] and int(row['Parent']) == observed['parent_work']
        assert int(row['Integrations']) == observed['evaluations'] and int(row['Reutilisations']) == observed['reused']
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert result == data('qualification.json')
        storage = json.loads((report / 'storage.json').read_text(encoding='utf-8'))
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({p: {k: v for k, v in r.items() if k not in ('inputs', 'cases', 'stdout')} for p, r in result.items()}, indent=2))


if __name__ == '__main__':
    main()
