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
    prior = report.parent / 'jolt-service-cohort-owner-20261102'
    index = json.loads((prior / 'archive.json').read_bytes())
    assert sha((prior / index['archive']).read_bytes()) == reference['archive_sha256']
    with tarfile.open(prior / index['archive'], 'r:xz') as stream:
        for platform in ('windows', 'linux'):
            prefix = f'baseline-{platform}/'
            for name in (n for n in files if n.startswith(prefix)):
                key = f'focused-{platform}/' + name[len(prefix):]
                assert files[name] == stream.extractfile(index['files'][key]['member']).read(), key
    expected = {f'rgn.lab-shared-scene-{i}' for i in range(5)}
    result = {}
    for platform in ('windows', 'linux'):
        before, candidate, after = [outputs(phase, platform) for phase in ('baseline', 'candidate', 'final')]
        assert set(before) == set(candidate) == set(after) == expected
        for phase in ('baseline', 'candidate', 'final'):
            prefix = f'{phase}-{platform}/'
            assert data(prefix + 'command.json')['returncode'] == 0
            reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert regression['passed'] and set(regression['selected_tests']) == expected
            assert regression['scopes'] == ['lab-shared-scene'] and all(s['passed'] for s in regression['stages'])
            assert raw(prefix + 'native.log').decode().count('Test Passed.') == 5
            inputs = data(prefix + 'inputs.json')
            assert set(plan['paths']).issubset(inputs)
            assert len(inputs) == (5 if phase == 'baseline' else 2)
            for name, digest in inputs.items():
                assert sha(raw(prefix + 'source/' + name).replace(b'\r\n', b'\n')) == digest, name
        assert sum(len(value.splitlines()) for value in before.values()) == 10950
        for name in expected:
            assert candidate[name] == after[name], name
            assert before[name].splitlines() == [l for l in after[name].splitlines() if not l.startswith('native_service_capability ')], name
        cases = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                 for value in after.values() for line in value.splitlines() if line.startswith('native_service_capability ')]
        assert len(cases) == 30
        assert {(r['category'], r['variant']) for r in cases} == {(c, v) for c in range(5) for v in (0, 4, 8, 12, 16, 20)}
        for row in cases:
            accepted = row['category'] == 0
            assert row['status'] == (0 if accepted else 4)
            assert row['cause'] == (0 if accepted else 2 if row['category'] == 4 else 3)
            assert row['work'] == (7 if accepted else 0)
            assert all(row[key] == int(accepted) for key in ('preparations', 'predictions', 'publications', 'source_updates'))
        build_names = [n.removesuffix('.xz') for n in files if n.startswith(f'final-{platform}/development/') and n.removesuffix('.xz').endswith('/build.log')]
        assert len(build_names) == 1 and b'Building CXX object' in raw(build_names[0]) and b'shared_scene_tests.cpp' in raw(build_names[0])
        result[platform] = dict(inputs=data(f'final-{platform}/inputs.json'), old_lines=10950,
                                accepted=6, early_refused=24, cases=cases,
                                stdout={name: sha(value.encode()) for name, value in after.items()})
    assert result['windows']['inputs'] == result['linux']['inputs'] and result['windows']['cases'] == result['linux']['cases']
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 4 and len(formats) == 2
    assert {(r['source'], r['mode']) for r in reviews} == {(n, m) for n in plan['paths'] for m in ('strict', 'cognitive')}
    for review in reviews:
        assert review['returncode'] == 0 and review['lf_sha256'] == result['windows']['inputs'][review['source']]
        assert any(f['source'] == review['source'] and f['lf_sha256'] == review['lf_sha256'] and f['passed'] for f in formats)
    test = raw('final-windows/source/' + plan['paths'][1])
    assert b'ObservedCohortSource() = default' not in test and b'scope.listening' not in test
    assert test.count(b'ObservedCohortSource scope{terrain_, input_.scenario, input_.starts[0]}') == 4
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
