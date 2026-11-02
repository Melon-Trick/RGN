"""Verify retained component-only scope evidence without running Native."""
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
        for platform in ('windows', 'linux'):
            result = json.loads(stream.read(platform + '/result.json'))
            assert result['returncode'] == 0 and result['summary']['passed']
            assert [s['name'] for s in result['summary']['stages']] == ['diff', 'revision', 'python-test_development_scopes']
            logs = [n for n in stream.namelist() if n.startswith(platform + '/development/') and n.endswith('/python-test_development_scopes.log')]
            assert len(logs) == 1 and re.search(r'Ran 20 tests in .*\n\nOK', stream.read(logs[0]).decode().replace('\r\n', '\n'))
            bounded = json.loads(stream.read(platform + '/bounded-plan.json'))
            assert bounded['returncode'] == 0 and bounded['plan']['change_inventory'] == 'declared-paths'
            expected = {**q['scope'], 'tests': q['scope']['tests'] + ['lab-physics-branch']}
            assert bounded['plan']['selection'] == expected
            policy = json.loads(stream.read(platform + '/source/tools/test/development.json'))
            assert policy['scopes']['lab-physical-cohort'] == q['scope']
            del policy['scopes']['lab-physical-cohort']
            previous = json.loads(stream.read('parent-development.json'))
            assert policy == previous and len(previous['scopes']) == q['old_scopes_unchanged']
            for name, digest in result['inputs'].items():
                value = stream.read(platform + '/source/' + name).replace(b'\r\n', b'\n')
                assert hashlib.sha256(value).hexdigest() == digest
    assert q['storage']['logical_bytes'] <= q['storage']['scratch_budget_bytes'] == 2097152
    print('PASS: archive, 20 exact-file Python tests/OS, bounded plans, five-category scope and six-test composition; no Native execution.')


if __name__ == '__main__':
    main()
