"""Check the selected header boundary, layouts, object identities and direct tests."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET

report = Path(__file__).resolve().parent
root = report.parents[3]
parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
qualification = json.loads((report / 'qualification.json').read_text())
assert hashlib.sha256((report / 'dependencies.png').read_bytes()).hexdigest() == qualification['dependencies_png_sha256']
archive_path = report / 'evidence.tar.xz'
assert hashlib.sha256(archive_path.read_bytes()).hexdigest() == qualification['archive_sha256']
with tarfile.open(archive_path) as archive:
    manifest = json.load(archive.extractfile('MANIFEST.json'))
    def read(name):
        item = manifest[name]
        data = archive.extractfile('blobs/' + item['sha256']).read()
        assert len(data) == item['bytes'] and hashlib.sha256(data).hexdigest() == item['sha256']
        return data
    for name in manifest:
        read(name)
    expected = {'rgn.editor-body-contact', 'rgn.editor-ground-support'}
    for platform, total, before_count in [('windows', 120, 64), ('linux', 96, 52)]:
        before = json.loads(read('owner/' + platform + '-before/measurement.json'))
        after = json.loads(read('owner/' + platform + '-after/measurement.json'))
        old = {entry['object']: entry for entry in before['entries']}
        new = {entry['object']: entry for entry in after['entries']}
        assert old.keys() == new.keys() and len(old) == total
        assert all(old[key]['sha256'] == new[key]['sha256'] for key in old)
        assert before['dependent_objects'] == before_count and after['dependent_objects'] == 14
        sizes = []
        for phase in ['before', 'after']:
            probes = json.loads(read('owner/' + platform + '-probes-' + phase + '/probes.json'))
            assert {probe['name'] for probe in probes} == {'runner', 'action', 'ground'}
            assert all(probe['exit_code'] == 0 for probe in probes)
            sizes.append({probe['name']: probe['layout_bytes'] for probe in probes})
        assert sizes[0] == sizes[1] == {'runner': 2992, 'action': 40, 'ground': 16}
        name = qualification[platform + '_final_receipt']
        receipt = json.loads(read(name))
        tests = expected | ({'rgn.editor-input'} if platform == 'windows' else set())
        assert receipt['passed'] and set(receipt['selected_tests']) == tests
        assert not receipt['selection']['java'] and not receipt['selection']['python']
        cases = ET.parse(io.BytesIO(read(name.rsplit('/', 1)[0] + '/tests.xml'))).findall('.//testcase')
        assert {case.attrib['name'] for case in cases} == tests
        assert all(all(case.find(tag) is None for tag in ['failure', 'error', 'skipped']) for case in cases)
    reference = json.loads(read('owner/behavior-comparison/baseline-identity.json'))
    assert reference['matches']
    typed = json.loads(read('owner/typed-borrow-comparison/identity.json'))
    assert typed['exit_code'] == typed['strict_exit_code'] == 0
    assert typed['sha256'] == reference['expected_sha256']
    commands = json.loads(read('linux/commands.json'))
    assert all(item['exit_code'] == 0 for item in commands)
    first = json.loads(read('linux-trial/commands.json'))
    assert all(item['exit_code'] == 0 for item in first)
    if args.check_source:
        for name, sha in qualification['source_sha256_lf'].items():
            assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Verified: dependencies64->14 /52->14;120/96 exact object identities;3/2 direct tests')
