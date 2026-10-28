"""Verify only the body-query input contract and its direct Ground consumer."""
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
    red_name = next(name for name in manifest if name.startswith('owner/red-result/') and name.endswith('regression.json'))
    red = json.loads(read(red_name))
    assert not red['passed'] and next(stage for stage in red['stages'] if stage['name'] == 'build')['passed']
    red_log = read(red_name.rsplit('/', 1)[0] + '/tests.log').decode()
    assert 'unrefused_body_query_contact=0' in red_log and 'invalid body query data must be refused' in red_log
    expected = {'rgn.editor-body-contact', 'rgn.editor-ground-support'}
    for platform in ['windows', 'linux']:
        name = qualification[platform + '_receipt']
        receipt = json.loads(read(name))
        assert receipt['passed'] and set(receipt['selected_tests']) == expected
        assert not receipt['selection']['java'] and not receipt['selection']['python']
        cases = ET.parse(io.BytesIO(read(name.rsplit('/', 1)[0] + '/tests.xml'))).findall('.//testcase')
        assert {case.attrib['name'] for case in cases} == expected
        assert all(case.find('failure') is None and case.find('skipped') is None
                   and case.find('error') is None for case in cases)
        output = next(case.findtext('system-out') for case in cases if case.attrib['name'] == 'rgn.editor-body-contact')
        for fragment in ['body_contact_geometry=48 relative_pairs=96', 'compact_body_contact_cases=12',
                         'body_query_invalid_anchors=108', 'body_query_center_overflows=12 unrepresentable_sweeps=84']:
            assert fragment in output
        last = read('owner/LastTest-windows.log' if platform == 'windows' else 'linux/LastTest.log').decode()
        assert 'variants=72 retained=0' in last
    commands = json.loads(read('linux/commands.json'))
    assert {item['name'] for item in commands} == {'strict-0', 'strict-1', 'cognitive-0', 'cognitive-1', 'development'}
    assert all(item['exit_code'] == 0 for item in commands)
    if args.check_source:
        for name, sha in qualification['source_sha256_lf'].items():
            assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Verified: 2 direct contracts per OS, 204 invalid queries per OS, 72 retained-support variants per OS')
