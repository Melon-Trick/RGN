"""Verify retained relocation evidence; no compilation or extraction required."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import zipfile


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def verify(current=False):
    report = Path(__file__).resolve().parent
    manifest = json.loads((report / 'manifest.json').read_text(encoding='utf-8'))
    archive = report / 'evidence.zip'
    assert digest(archive.read_bytes()) == manifest['archive_sha256']
    with zipfile.ZipFile(archive) as evidence:
        assert sorted(evidence.namelist()) == sorted(e['path'] for e in manifest['files'])
        for entry in manifest['files']:
            raw = evidence.read(entry['path'])
            assert len(raw) == entry['bytes'] and digest(raw) == entry['sha256'], entry['path']
        read_json = lambda name: json.loads(evidence.read(name))
        relocation = read_json('relocation.json')
        source_count = 0
        for entry in relocation['files']:
            old = evidence.read('reference/' + entry['path'])
            live_name = entry.get('moved_to', entry['path'])
            new = evidence.read('current/' + live_name)
            assert digest(old) == entry['before_sha256'], entry['path']
            assert digest(new) == entry['after_sha256'], live_name
            expected = old
            for before, after in relocation['replacements'].items():
                expected = expected.replace(before.encode(), after.encode())
            assert new == expected, live_name
            if entry['path'].endswith(('.h', '.cpp')):
                source_count += 1
                if current:
                    root = report.parents[3]
                    actual = (root / live_name).read_bytes().replace(b'\r\n', b'\n')
                    assert actual == new.replace(b'\r\n', b'\n'), live_name
                    if 'moved_to' in entry:
                        assert not (root / entry['path']).exists()
        assert source_count == 35 and len(relocation['files']) == 36
        for platform in ('windows', 'linux'):
            selected = []
            for role, count in (('validation', 9), ('remaining', 7)):
                matches = [n for n in evidence.namelist()
                           if n.startswith(role + '-' + platform + '/development/')
                           and n.endswith('/regression.json')]
                assert len(matches) == 1
                result = read_json(matches[0])
                assert result['passed'] and all(s['passed'] for s in result['stages'])
                assert len(result['selection']['tests']) == result['tests'] == len(result['selected_tests']) == count
                base = matches[0].rsplit('/', 1)[0] + '/'
                tests_log = evidence.read(base + 'tests.log').decode('utf-8')
                assert f'100% tests passed, 0 tests failed out of {count}' in tests_log
                python_file = 'test_motion_control_packages' if role == 'validation' else 'test_development_scopes'
                python_log = evidence.read(base + 'python-' + python_file + '.log').decode('utf-8')
                assert int(re.search(r'Ran (\d+) tests', python_log)[1]) == (8 if role == 'validation' else 24)
                assert python_log.rstrip().endswith('OK')
                selected.extend(result['selection']['tests'])
            assert len(set(selected)) == 16
            after = read_json('after-' + platform + '.json')
            assert len(after['objects']) == len(after['rebuilt_selected']) == 18
            assert not after['not_rebuilt_selected'] and not after['missing_objects']
            assert len(after['same_objects']) == 17 and len(after['different_objects']) == 1
            reference_name = 'reference-object-' + platform + '.json'
            fresh = read_json(reference_name)
            assert fresh['returncode'] == 0 and fresh['restored_current_sources']
            assert fresh['reference_matches_relocated'] and not fresh['reference_matches_cached_before']
            assert fresh['object'] == after['different_objects'][0]
        assert b'needs an owning subpackage' in evidence.read('guard-before.log')
        assert b'238' in evidence.read('guard-after.log')
    print('Verified: 36 path-only files; 35 source bodies; 16 CTests per OS; 18 rebuilt objects per OS.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    verify(parser.parse_args().current)
