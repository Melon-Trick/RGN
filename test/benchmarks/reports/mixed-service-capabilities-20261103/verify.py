"""Verify retained native capability calls and historical outputs, without rebuilding."""
from pathlib import Path
import csv, hashlib, io, json, lzma, re, sys, tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2])
        files = {p.relative_to(owner).as_posix(): p.read_bytes() for p in owner.rglob('*') if p.is_file()}
    else:
        index = json.loads((report / 'archive.json').read_bytes())
        archive = report / index['archive']
        assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
        files = {}
        with tarfile.open(archive, 'r:xz') as stream:
            for name, entry in index['files'].items():
                raw = stream.extractfile(entry['member']).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256'], name
                files[name] = raw

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(phase, platform):
        text = raw(f'{phase}-{platform}/native.log').decode().replace('\r\n', '\n')
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text, re.S))

    plan, reference = data('plan.json'), data('baseline-reference.json')
    assert len(plan['paths']) == 2 and not plan['retired'] and not plan['wiring']
    prior = report.parent / 'service-cohort-capabilities-20261102'
    index = json.loads((prior / 'archive.json').read_bytes())
    assert sha((prior / index['archive']).read_bytes()) == reference['archive_sha256']
    with tarfile.open(prior / index['archive'], 'r:xz') as stream:
        for platform in ('windows', 'linux'):
            prefix = f'baseline-{platform}/'
            for name in (n for n in files if n.startswith(prefix)):
                key = f'final-{platform}/' + name[len(prefix):]
                assert files[name] == stream.extractfile(index['files'][key]['member']).read(), key
    expected = {f'rgn.lab-shared-scene-{i}' for i in range(5)}
    result = {}
    for platform in ('windows', 'linux'):
        before, after = [outputs(phase, platform) for phase in ('baseline', 'final')]
        assert set(before) == set(after) == expected
        for phase in ('baseline', 'final'):
            prefix = f'{phase}-{platform}/'
            assert data(prefix + 'command.json')['returncode'] == 0
            reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert regression['passed'] and set(regression['selected_tests']) == expected
            assert regression['scopes'] == ['lab-shared-scene'] and all(s['passed'] for s in regression['stages'])
            assert raw(prefix + 'native.log').decode().count('Test Passed.') == 5
            inputs = data(prefix + 'inputs.json')
            assert len(inputs) == 2
            assert plan['paths'][1] in inputs
            if phase == 'final': assert set(inputs) == set(plan['paths'])
            for name, digest in inputs.items():
                assert sha(raw(prefix + 'source/' + name).replace(b'\r\n', b'\n')) == digest, name
        assert sum(len(value.splitlines()) for value in before.values()) == 10980
        for name in expected:
            assert before[name].splitlines() == [l for l in after[name].splitlines() if not l.startswith('native_mixed_capability ')], name
        cases = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                 for value in after.values() for line in value.splitlines() if line.startswith('native_mixed_capability ')]
        assert len(cases) == 30
        assert {(r['category'], r['variant']) for r in cases} == {(c, v) for c in range(5) for v in (0, 4, 8, 12, 16, 20)}
        for row in cases:
            assert row['members'] == 3 and row['member'] in range(3) and row['body'] in range(3)
            assert row['reverse'] == int(row['variant'] >= 12)
            assert row['action'] == int(row['category'] == 2)
            assert row['formed'] == (2 if row['category'] == 3 else 0)
            assert all(row[key] == 0 for key in ('preparations', 'work', 'publications', 'source_updates'))
            if row['category'] != 3: assert row['member'] == (row['variant'] // 4) % 3
            else: assert row['member'] < 2
        for category in (0, 1, 2, 4):
            selected = [r for r in cases if r['category'] == category]
            assert {r['member'] for r in selected} == {0, 1, 2}
            assert {r['body'] for r in selected} == {0, 1, 2}
        build_phase = 'assembly' if platform == 'windows' else 'final'
        if platform == 'windows': assert data('assembly-windows/inputs.json') == data('final-windows/inputs.json')
        build_names = [n.removesuffix('.xz') for n in files if n.startswith(f'{build_phase}-{platform}/development/') and n.removesuffix('.xz').endswith('/build.log')]
        assert len(build_names) == 1 and b'Building CXX object' in raw(build_names[0]) and b'shared_scene_tests.cpp' in raw(build_names[0])
        result[platform] = dict(inputs=data(f'final-{platform}/inputs.json'), old_lines=10980,
                                groups=30, members=90, action_owners=6, formation_members=12, cases=cases,
                                stdout={name: sha(value.encode()) for name, value in after.items()})
    assert result['windows']['inputs'] == result['linux']['inputs'] and result['windows']['cases'] == result['linux']['cases']
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 4 and len(formats) == 2
    assert {(r['source'], r['mode']) for r in reviews} == {(n, m) for n in plan['paths'] for m in ('strict', 'cognitive')}
    for review in reviews:
        assert review['returncode'] == 0 and review['lf_sha256'] == result['windows']['inputs'][review['source']]
        assert any(f['source'] == review['source'] and f['lf_sha256'] == review['lf_sha256'] and f['passed'] for f in formats)
    fixture = raw('final-windows/source/' + plan['paths'][0])
    assert b'registerActionHandler' in fixture and b'pendingAction' in fixture and b'prepareMovingFormation' in fixture
    assert b'navigation_service_state.h' not in fixture
    assert b'progress_execution.h' not in fixture and b'mixed_scalar_probe' not in fixture
    diagnostic = raw('length-probe-windows/native.log').decode()
    assert 'mixed_layout_probe first=2.98023224e-08' in diagnostic
    assert 'mixed_scalar_probe length=2.98023224e-08 status=0 steps=1 end=0' in diagnostic
    assert 'mixed_formation_setup status=2 failure=5' in diagnostic
    for platform in ('windows', 'linux'):
        assert data(f'candidate-{platform}/command.json')['returncode'] != 0
    assert data('render-linux.json')['returncode'] == 0
    metrics = list(csv.DictReader(io.StringIO(raw('metrics.csv').decode())))
    assert len(metrics) == 5
    for category, row in enumerate(metrics):
        case = next(r for r in result['windows']['cases'] if r['category'] == category)
        for column, key in [('Preparation', 'preparations'), ('Publication', 'publications'), ('Update', 'source_updates'), ('Travail', 'work')]:
            assert int(row[column]) == case[key]
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({platform: {k: v for k, v in row.items() if k not in ('inputs', 'cases', 'stdout')} for platform, row in result.items()}, indent=2))


if __name__ == '__main__':
    main()
