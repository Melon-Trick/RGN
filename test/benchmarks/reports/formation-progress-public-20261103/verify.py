"""Recheck the shared C/Java corpus and actual rebuilt backend provenance."""
from pathlib import Path
import csv
import hashlib
import json
import lzma
import re
import sys
import tarfile


def sha(raw):
    return hashlib.sha256(raw.replace(b'\r\n', b'\n')).hexdigest()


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
        assert archive.stat().st_size == index['bytes']
        assert hashlib.sha256(archive.read_bytes()).hexdigest() == index['sha256']
        files = {}
        with tarfile.open(archive, 'r:xz') as stream:
            for name, entry in index['files'].items():
                raw = stream.extractfile(entry['member']).read()
                assert len(raw) == entry['bytes'] and hashlib.sha256(raw).hexdigest() == entry['sha256']
                files[name] = raw

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name + '.xz'])

    def data(name):
        return json.loads(raw(name))

    def output(phase, platform):
        text = raw(f'{phase}-{platform}/native.log').decode().replace('\r\n', '\n')
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', text, re.S))

    def rows(text):
        return [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                for line in text.splitlines() if line.startswith('public_formation_progress ')]

    plan, backend = data('plan.json'), data('backend-paired.json')
    assert data('restoration-paired.json')['exact_bytes_restored']
    assert sha(raw('backend-current.cpp')) == backend['current']
    assert sha(raw('backend-legacy.cpp')) == backend['legacy']
    assert sha(raw('consumer-current.h')) == backend['consumer_current']
    assert sha(raw('consumer-legacy.h')) == backend['consumer_legacy']
    prior = report.parent / 'formation-progress-contract-20261103'
    index = json.loads((prior / 'archive.json').read_bytes())
    assert hashlib.sha256((prior / index['archive']).read_bytes()).hexdigest() == backend['archive_sha256']
    with tarfile.open(prior / index['archive'], 'r:xz') as stream:
        assert stream.extractfile(index['files'][backend['archive_entry']]['member']).read() == raw('backend-legacy.cpp')
        assert stream.extractfile(index['files'][backend['consumer_archive_entry']]['member']).read() == raw('consumer-legacy.h')
    expected_tests = {'rgn.moving-formation-api', 'rgn.moving-formation-progress-api'}
    expected_cases = {(c, v) for c in range(5) for v in range(6)}
    result = {}
    for platform in ('windows', 'linux'):
        by_phase = {}
        for phase in ('red-paired', 'final-paired'):
            prefix = f'{phase}-{platform}/'
            code = data(prefix + 'command.json')['returncode']
            assert (code == 0) == (phase == 'final-paired')
            reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert set(regression['selected_tests']) == expected_tests
            assert regression['scopes'] == ['moving-formation-api']
            assert regression['passed'] == (phase == 'final-paired')
            native = output(phase, platform)
            assert native['rgn.moving-formation-api'] == 'Moving formation ABI contracts passed\n'
            c_cases = rows(native['rgn.moving-formation-progress-api'])
            java_phase = phase
            java_prefix = f'java-{java_phase}-{platform}/'
            assert (data(java_prefix + 'command.json')['returncode'] == 0) == (phase == 'final-paired')
            command = data(java_prefix + 'command.json')['command']
            assert ':rgn-java:nativeTest' in command
            assert '-PnativeTestMain=fr.vriege.rgn.JavaMovingFormationTest' in command
            java_cases = rows(raw(java_prefix + 'output.log').decode())
            assert c_cases == java_cases and len(c_cases) == 30
            assert {(r['category'], r['variant']) for r in c_cases} == expected_cases
            libraries = data(prefix + 'libraries.json')
            assert libraries and ('librgn_c.dll' if platform == 'windows' else 'librgn_c.so') in libraries
            assert libraries == data(java_prefix + 'libraries.json')
            inputs = data(prefix + 'inputs.json')
            for name, digest in inputs.items():
                assert sha(raw(prefix + 'source/' + name)) == digest
            assert inputs[backend['source']] == backend['legacy' if phase == 'red-paired' else 'current']
            assert inputs[backend['consumer']] == backend['consumer_legacy' if phase == 'red-paired' else 'consumer_current']
            java_inputs = data(java_prefix + 'inputs.json')
            for name in [p for p in plan['paths'] if p.endswith(('.java', '.csv'))] + [backend['source'], backend['consumer']]:
                assert inputs[name] == java_inputs[name]
            for row in c_cases:
                category = row['category']
                if phase == 'red-paired' and category == 0:
                    assert (row['status'], row['failure'], row['matched'], row['steps']) == (2, 5, 0, 1)
                else:
                    assert row['matched'] == 1
                    assert (row['status'], row['failure']) == [(0, 0), (0, 0), (4, 7), (2, 3), (3, 2)][category]
                if category in (2, 3, 4):
                    assert row['updates'] == 0 and row['steps'] == (1 if category == 2 else 0)
                elif row['matched']:
                    assert row['steps'] > 0 and row['updates'] > 0
            by_phase[phase] = c_cases
        assert all(a == b for a, b in zip(by_phase['red-paired'][6:], by_phase['final-paired'][6:]))
        # Source restoration must invalidate the object, not merely yield a green no-work test.
        build_logs = [n.removesuffix('.xz') for n in files if n.startswith(f'final-paired-{platform}/development/')
                      and n.removesuffix('.xz').endswith('/build.log')]
        assert len(build_logs) == 1
        build = raw(build_logs[0])
        assert b'Building CXX object' in build and b'navigation_moving_formation.cpp' in build
        result[platform] = dict(cases=by_phase['final-paired'], native_tests=2, java_main=1,
                                backend_lf_sha256=backend['current'],
                                inputs=data(f'final-paired-{platform}/inputs.json'))
    assert result['windows']['cases'] == result['linux']['cases']
    assert result['windows']['inputs'] == result['linux']['inputs']
    cpp = plan['paths'][0]
    reviews = data('review-final/results.json')
    assert len(reviews) == 2 and {r['mode'] for r in reviews} == {'strict', 'cognitive'}
    for row in reviews:
        assert row['returncode'] == 0 and row['source'] == cpp
        assert row['lf_sha256'] == result['windows']['inputs'][cpp]
    assert data('format.json')[0]['lf_sha256'] == result['windows']['inputs'][cpp]
    fmt = 'java-format-qualified-windows/'
    assert data(fmt + 'command.json')['returncode'] == 0
    assert 'qualified_spotless_inputs=2' in raw(fmt + 'output.log').decode()
    for row in data('java-imports.json'):
        assert row['passed'] and row['lf_sha256'] == result['windows']['inputs'][row['source']]
        assert data(fmt + 'inputs.json')[row['source']] == row['lf_sha256']
    for prefix in ('selection-qualified-windows/', 'selection-linux/development/'):
        names = [n for n in files if n.startswith(prefix) and n.endswith('/regression.json')]
        assert len(names) == 1 and data(names[0])['passed']
        regression = data(names[0])
        assert regression['scopes'] == ['tools']
        assert [s['name'] for s in regression['stages']] == ['diff', 'revision', 'python-test_development_scopes']
        log = names[0].removesuffix('regression.json') + 'python-test_development_scopes.log'
        assert 'Ran 22 tests' in raw(log).decode()
    corpus = list(csv.DictReader(raw('final-paired-windows/source/' + plan['paths'][3]).decode().splitlines()))
    assert len(corpus) == 30
    for fixture, row in zip(corpus, result['windows']['cases']):
        assert all(int(fixture[k]) == row[k] for k in ('category', 'variant', 'status', 'failure'))
    metrics = list(csv.DictReader(raw('metrics.csv').decode().splitlines()))
    assert len(metrics) == 5 and data('render-linux.json')['returncode'] == 0
    for category, row in enumerate(metrics):
        assert row['Cas C / Java par OS'] == '6 / 6'
        assert row['Programmes rejoues'] == ('6 / 6' if category < 2 else '0 / 0')
        assert row['Refus types'] == ('0 / 0' if category < 2 else '6 / 6')
    assert data('daemon-cleanup.json')['owned_gradle_daemon']
    assert data('daemon-cleanup.json')['terminated']
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print('C/Java: 30 matching cases per OS; six red controls per port/OS; exact backend restored and rebuilt.')


if __name__ == '__main__':
    main()
