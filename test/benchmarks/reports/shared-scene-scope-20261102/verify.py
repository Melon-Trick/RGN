"""Verify the exact-file selection campaign without executing Native."""
from pathlib import Path
import hashlib
import json
import re
import zipfile


def main():
    report = Path(__file__).resolve().parent
    q = json.loads((report / 'qualification.json').read_text(encoding='utf-8'))
    archive = report / 'evidence.zip'
    assert archive.stat().st_size == q['archive']['bytes']
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive']['sha256']
    with zipfile.ZipFile(archive) as stream:
        assert set(stream.namelist()) == set(q['archive']['files'])
        for name, entry in q['archive']['files'].items():
            value = stream.read(name)
            assert len(value) == entry['bytes'] and hashlib.sha256(value).hexdigest() == entry['sha256']

        def data(name):
            return json.loads(stream.read(name))

        previous = data('parent-development.json')
        assert q['scope'] == data('qualified-physical-profile.json')
        assert len(previous['scopes']) == q['old_scopes_unchanged']
        for platform in ('windows', 'linux'):
            prefix = 'green-' + platform + '/'
            assert data(prefix + 'command.json')['returncode'] == 0
            logs = [n for n in stream.namelist() if n.startswith(prefix + 'development/') and n.endswith('/python-test_development_scopes.log')]
            assert len(logs) == 1
            assert re.search(r'Ran 21 tests in .*\n\nOK', stream.read(logs[0]).decode().replace('\r\n', '\n'))
            summaries = [n for n in stream.namelist() if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(summaries) == 1
            summary = data(summaries[0])
            assert summary['passed'] and [s['name'] for s in summary['stages']] == ['diff', 'revision', 'python-test_development_scopes']
            policy = data(prefix + 'source/tools/test/development.json')
            assert policy['scopes'].pop('lab-shared-scene') == q['scope'] and policy == previous
            for label in ('direct', 'combined'):
                item = data(prefix + label + '-plan.json')
                assert item['returncode'] == 0
                plan = json.loads(item['stdout'])
                expected = q['scope'] if label == 'direct' else dict(q['scope'], targets=q['scope']['targets'] + ['rgn.lab-physics-branch'], tests=q['scope']['tests'] + ['lab-physics-branch'])
                assert plan['selection'] == expected and plan['change_inventory'] == 'declared-paths'
                assert plan['declared_paths'] == ['test/lab/tests/shared_scene_tests.cpp']
            inputs = data(prefix + 'inputs.json')
            assert inputs == q['platforms'][platform]['inputs'] and len(inputs) == 3
            for name, digest in inputs.items():
                assert hashlib.sha256(stream.read(prefix + 'source/' + name).replace(b'\r\n', b'\n')).hexdigest() == digest
        assert data('red-windows/command.json')['returncode'] == 1
        logs = [n for n in stream.namelist() if n.startswith('red-windows/development/') and n.endswith('/python-test_development_scopes.log')]
        assert len(logs) == 1
        red = stream.read(logs[0]).decode()
        assert 'Unknown scopes: lab-shared-scene' in red and 'FAILED (errors=1)' in red and 'Ran 21 tests' in red
    assert q['storage']['logical_bytes'] <= q['storage']['scratch_budget_bytes'] == 2097152
    assert not q['storage']['linux']['present']
    print('PASS: red witness, 21 exact-file Python tests/OS, bounded five/six-test plans and unchanged existing scopes; no Native execution.')


if __name__ == '__main__':
    main()
