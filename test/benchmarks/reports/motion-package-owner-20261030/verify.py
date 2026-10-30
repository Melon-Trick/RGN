"""Verify the original refusal and only the targeted ownership regressions."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    report = Path(__file__).resolve().parent
    with tarfile.open(report / 'evidence.tar.xz') as archive:
        manifest = json.loads((report / 'contents.json').read_text(encoding='utf-8'))
        assert set(archive.getnames()) == set(manifest)
        def data(name):
            return archive.extractfile(name).read()
        def read(name):
            return json.loads(data(name))
        for name, expected in manifest.items():
            value = data(name)
            assert len(value) == expected['bytes'] and hashlib.sha256(value).hexdigest() == expected['sha256']
        before = [name for name in manifest if name.startswith('before/') and name.endswith('/python-test_motion_control_packages.log')]
        assert len(before) == 1
        assert b'FAILED (failures=1)' in data(before[0]) and b'test_shared_controller_intent_is_a_kernel_value' in data(before[0])
        for host in ('windows', 'linux'):
            receipts = [name for name in manifest if name.startswith(host + '/') and name.endswith('/regression.json')]
            assert len(receipts) == 1
            receipt = read(receipts[0])
            assert receipt['passed'] and receipt['selected_tests'] == ['rgn.motion-control-packages']
            directory = receipts[0].removesuffix('regression.json')
            cases = ET.fromstring(data(directory + 'tests.xml')).findall('.//testcase')
            assert len(cases) == 1 and not any(cases[0].find(tag) is not None for tag in ('failure', 'error', 'skipped'))
            assert b'Ran 8 tests' in data(directory + 'tests.xml')
            assert b'Ran 8 tests' in data(directory + 'python-test_motion_control_packages.log')
            assert b'Ran 9 tests' in data(directory + 'python-test_development_scopes.log')
            assert b'ninja: no work to do.' in data(directory + 'build.log')
        qualification = read('qualification.json')
        assert not qualification['runtime_sources_changed']
        assert read('actual-audit.json')['headers'] == 235 and read('actual-audit.json')['failures'] == []
        if args.check_source:
            for name, expected in qualification['inputs'].items():
                value = (report.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')
                assert hashlib.sha256(value).hexdigest() == expected, name
    print('Motion ownership: original refusal retained; 1 CTest + 8 boundary + 9 scope tests per OS pass')


if __name__ == '__main__':
    main()
