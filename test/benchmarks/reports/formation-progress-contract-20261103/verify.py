"""Recheck retained targeted evidence; no build, execution or output inference."""
from pathlib import Path
import csv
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

    plan = data('plan.json')
    expected = {'rgn.moving-formation', 'rgn.moving-formation-extent',
                'rgn.engine-moving-formation', 'rgn.moving-formation-api'}
    lab = {f'rgn.lab-shared-scene-{i}' for i in range(5)}
    expected |= lab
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
            assert regression['scopes'] == ['formation-progress']
            assert all(s['passed'] for s in regression['stages'])
            assert raw(prefix + 'native.log').decode().count('Test Passed.') == 9
            inputs = data(prefix + 'inputs.json')
            assert set(inputs) == set(plan['paths'])
            for name, digest in inputs.items():
                assert sha(raw(prefix + 'source/' + name).replace(b'\r\n', b'\n')) == digest
        for name in lab:
            assert before[name] == after[name], name
        old_lines = sum(len(before[name].splitlines()) for name in lab)
        assert old_lines == 11010
        extent = 'rgn.moving-formation-extent'
        assert before[extent].splitlines() == [line for line in after[extent].splitlines()
                                              if not line.startswith('formation_progress ')]
        for name in expected - lab - {extent}:
            assert before[name] == after[name], name
        cases = [dict(re.findall(r'(\w+)=([^ ]+)', line)) for line in after[extent].splitlines()
                 if line.startswith('formation_progress ')]
        assert len(cases) == 30
        assert {(int(r['category']), int(r['variant'])) for r in cases} == {(c, v) for c in range(5) for v in range(6)}
        for row in cases:
            category, steps = int(row['category']), int(row['steps'])
            assert int(row['refused']) == int(category in (2, 3))
            if category == 2:
                assert steps == 1
            elif category == 3:
                assert steps == 0
            else:
                assert steps > 0 and float(row['terminal']) > 0
        red = outputs('red', platform)
        assert 'positive scalar length reaches its exact endpoint' in red[extent]
        assert 'mixed_formation_setup status=2 failure=5' in red['rgn.lab-shared-scene-3']
        assert data(f'red-{platform}/command.json')['returncode'] != 0
        candidate = outputs('candidate', platform)
        assert data(f'candidate-{platform}/command.json')['returncode'] != 0
        assert 'intermediate guide points do not cause artificial stopping' in candidate['rgn.moving-formation']
        for name in lab:
            assert candidate[name] == after[name]
        # The mixed fixture was actually rebuilt in red, then kept unchanged;
        # the final native implementation and extent test are really rebuilt.
        header = plan['paths'][4]
        assert data(f'red-{platform}/inputs.json')[header] == inputs[header]
        for phase, needles in [('red', (b'shared_scene_tests.cpp',)),
                               ('final', (b'navigation_moving_formation.cpp', b'moving_formation_extent_tests.cpp'))]:
            logs = [n.removesuffix('.xz') for n in files
                    if n.startswith(f'{phase}-{platform}/development/') and n.removesuffix('.xz').endswith('/build.log')]
            assert len(logs) == 1
            build = raw(logs[0])
            assert b'Building CXX object' in build and all(n in build for n in needles)
        result[platform] = dict(inputs=data(f'final-{platform}/inputs.json'), cases=cases,
                                historical_lab_lines=old_lines, tests=9,
                                stdout={n: sha(v.encode()) for n, v in after.items()})
    assert result['windows']['inputs'] == result['linux']['inputs']
    assert result['windows']['cases'] == result['linux']['cases']
    reviews = data('review-final/results.json')
    assert len(reviews) == 10
    inherited = {('modules/rgn-engine/src/motion/control/navigation_moving_formation.cpp', 'cognitive'):
                 ('buildMovingFormation', 53),
                 ('modules/rgn-engine/tests/moving_formation_extent_tests.cpp', 'cognitive'):
                 ('supportedPlacement', 32)}
    for row in reviews:
        assert row['lf_sha256'] == result['windows']['inputs'][row['source']]
        exception = inherited.get((row['source'], row['mode']))
        if exception:
            function, complexity = exception
            log = raw('review-final/' + row['log']).decode()
            assert row['returncode'] != 0
            assert log.count('error:') == 1
            assert f"function '{function}' has cognitive complexity of {complexity}" in log
            a, b = [raw(f'{phase}-windows/source/' + row['source']).decode().replace('\r\n', '\n')
                    for phase in ('baseline', 'final')]
            if function == 'buildMovingFormation':
                marker = 'NavigationMovingFormationResult\nbuildMovingFormation'
                assert a[a.index(marker):] == b[b.index(marker):]
            else:
                start, end = 'void supportedPlacement()', 'void generatedBounds()'
                assert a[a.index(start):a.index(end)] == b[b.index(start):b.index(end)]
        else:
            assert row['returncode'] == 0, row['source']
    formats = data('format.json')
    assert len(formats) == 5 and all(r['passed'] for r in formats)
    for row in formats:
        assert row['lf_sha256'] == result['windows']['inputs'][row['source']]
    metrics = list(csv.DictReader(raw('metrics.csv').decode().splitlines()))
    assert len(metrics) == 5
    for category, row in enumerate(metrics):
        selected = [r for r in result['windows']['cases'] if int(r['category']) == category]
        assert int(row['Variantes par OS']) == len(selected)
        assert int(row['Refus attendus']) == sum(int(r['refused']) for r in selected)
        assert {int(s.strip()) for s in row['Pas observes'].split('/')} == {int(r['steps']) for r in selected}
    assert data('render-linux.json')['returncode'] == 0
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({p: {k: v for k, v in row.items() if k in ('historical_lab_lines', 'tests')}
                      for p, row in result.items()}, indent=2))


if __name__ == '__main__':
    main()
