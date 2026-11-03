"""Verify source identities, direct regressions and retained reviews without rebuilding."""
from pathlib import Path
import hashlib
import json
import lzma
import re
import sys
import tarfile


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2])
        files = {p.relative_to(owner).as_posix(): p.read_bytes()
                 for p in owner.rglob('*') if p.is_file()}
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
    prior = report.parent / 'formation-progress-contract-20261103'
    index = json.loads((prior / 'archive.json').read_bytes())
    assert sha((prior / index['archive']).read_bytes()) == reference['archive_sha256']
    with tarfile.open(prior / index['archive'], 'r:xz') as stream:
        for platform in ('windows', 'linux'):
            prefix = f'baseline-{platform}/'
            for name in (n for n in files if n.startswith(prefix)):
                key = f'final-{platform}/' + name[len(prefix):]
                assert files[name] == stream.extractfile(index['files'][key]['member']).read(), key
    expected = {'rgn.moving-formation', 'rgn.moving-formation-extent',
                'rgn.engine-moving-formation', 'rgn.moving-formation-api'}
    result = {}
    for platform in ('windows', 'linux'):
        before, after = [outputs(phase, platform) for phase in ('baseline', 'final')]
        assert set(after) == expected and expected <= set(before)
        assert data(f'baseline-{platform}/command.json')['returncode'] == 0
        prefix = f'final-{platform}/'
        assert data(prefix + 'command.json')['returncode'] == 0
        reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['passed'] and set(regression['selected_tests']) == expected
        assert regression['scopes'] == ['formation-candidate']
        assert all(s['passed'] for s in regression['stages'])
        assert raw(prefix + 'native.log').decode().count('Test Passed.') == 4
        inputs = data(prefix + 'inputs.json')
        assert set(inputs) == set(plan['paths'])
        for name, digest in inputs.items():
            assert sha(raw(prefix + 'source/' + name).replace(b'\r\n', b'\n')) == digest
        for name in expected:
            assert before[name] == after[name], name
        lines = sum(len(after[n].splitlines()) for n in expected)
        assert lines == 34
        cases = [line for line in after['rgn.moving-formation-extent'].splitlines()
                 if line.startswith('formation_progress ')]
        assert len(cases) == 30
        assert {(int(c), int(v)) for line in cases
                for c, v in re.findall(r'category=(\d+) variant=(\d+)', line)} == {(c, v) for c in range(5) for v in range(6)}
        builds = [n.removesuffix('.xz') for n in files if n.startswith(prefix + 'development/')
                  and n.removesuffix('.xz').endswith('/build.log')]
        assert len(builds) == 1
        build = raw(builds[0])
        assert b'Building CXX object' in build
        assert b'navigation_moving_formation.cpp' in build and b'moving_formation_extent_tests.cpp' in build
        result[platform] = dict(inputs=inputs, tests=4, unchanged_stdout_lines=lines,
                                retained_progress_cases=30,
                                stdout={n: sha(v.encode()) for n, v in after.items()})
    assert result['windows']['inputs'] == result['linux']['inputs']
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 4 and len(formats) == 2
    assert {(r['source'], r['mode']) for r in reviews} == {(n, m) for n in plan['paths'] for m in ('strict', 'cognitive')}
    for row in reviews:
        assert row['returncode'] == 0
        assert row['lf_sha256'] == result['windows']['inputs'][row['source']]
        if row['mode'] == 'cognitive':
            assert not raw('review-final/' + row['log']).decode().strip()
        assert '--config-file' in ' '.join(row['command'])
        assert not any('Threshold' in arg for arg in row['command'])
    for row in formats:
        assert row['passed'] and row['lf_sha256'] == result['windows']['inputs'][row['source']]
    source = raw('final-windows/source/' + plan['paths'][0]).decode().replace('\r\n', '\n')
    begin = source.index('NavigationMovingFormationResult\nbuildMovingFormation')
    orchestrator = source[begin:]
    steps = ['captureMembers(work)', 'captureGuide(work, guide, radius)',
             'prepareLayouts(work, guide, distances, radius)',
             'executor(settings.executionMode)(work, guide, targets)', 'sealCandidate(work)']
    offsets = [orchestrator.index(step) for step in steps]
    assert offsets == sorted(offsets) and all(orchestrator.count(step) == 1 for step in steps)
    assert len(source.splitlines()) < 600
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({p: {k: v for k, v in row.items() if k not in ('inputs', 'stdout')}
                      for p, row in result.items()}, indent=2))


if __name__ == '__main__':
    main()
