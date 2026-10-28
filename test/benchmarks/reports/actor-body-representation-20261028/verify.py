"""Verify retained, targeted evidence; optional current source check."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET

REPORT = Path(__file__).resolve().parent
ROOT = REPORT.parents[3]
arguments = argparse.ArgumentParser()
arguments.add_argument('--check-source', action='store_true')
args = arguments.parse_args()
qualification = json.loads((REPORT / 'qualification.json').read_text())
assert hashlib.sha256((REPORT / 'extents.png').read_bytes()).hexdigest() == qualification['extents_png_sha256']
archive_path = REPORT / 'evidence.tar.xz'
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
    expected = {'rgn.editor-actor-body', 'rgn.editor-body-contact', 'rgn.editor-traffic'}
    for platform in ['windows', 'linux']:
        name = qualification[platform + '_final_receipt']
        receipt = json.loads(read(name))
        assert receipt['passed'] and not receipt['selection']['java'] and not receipt['selection']['python']
        tests = expected | ({'rgn.editor-input'} if platform == 'windows' else set())
        assert set(receipt['selected_tests']) == tests
        junit = ET.parse(io.BytesIO(read(name.rsplit('/', 1)[0] + '/tests.xml')))
        cases = junit.findall('.//testcase')
        assert {case.attrib['name'] for case in cases} == tests
        assert all(case.find('failure') is None and case.find('skipped') is None for case in cases)
        output = {case.attrib['name']: case.findtext('system-out', '') for case in cases}
        assert 'body_representation_cases=60' in output['rgn.editor-actor-body']
        assert 'body_invalid_refusals=106' in output['rgn.editor-actor-body']
        assert 'compact_body_contact_cases=12' in output['rgn.editor-body-contact']
        assert 'physical arrival, persistence and native costs passed' in output['rgn.editor-traffic']
        if platform == 'windows':
            assert 'compact_body_selection_cases=6' in output['rgn.editor-input']
    red = next(name for name in manifest if name.startswith('owner/red-corrected/') and name.endswith('regression.json'))
    assert not json.loads(read(red))['passed']
    assert any('rendered mesh must represent the native collision primitive' in read(name).decode(errors='replace')
               for name in manifest if name.startswith('owner/red-corrected/') and name.endswith('.log'))
    memory = read('linux/memcheck.log').decode()
    assert 'ERROR SUMMARY: 0 errors' in memory and 'All heap blocks were freed' in memory
    commands = {item['name']: item for item in json.loads(read('linux/commands.json'))}
    for name in ['strict-0', 'strict-4', 'strict-5', 'cognitive-0', 'cognitive-4', 'cognitive-5']:
        assert commands[name]['exit_code'] == 0
    final = {item['name']: item for item in json.loads(read('linux-final/commands.json'))}
    assert final['strict-0']['exit_code'] == final['strict-1']['exit_code'] == 0
    assert final['cognitive-0']['exit_code'] == 0
    assert final['cognitive-1']['exit_code'] == 1
    inherited = json.loads(read('owner/inherited-traffic-cognition.json'))
    assert inherited['baseline_body_identical'] and inherited['complexity'] == 33
    assert 'complexity of 33 (threshold 25)' in read('linux-final/cognitive-1.log').decode()
    assert all(item['exit_code'] == 0 for item in json.loads(read('owner/ui-review/commands.json')))
    for platform in ['windows', 'linux']:
        receipt = json.loads(read(qualification[platform + '_include_receipt']))
        assert receipt['passed'] and set(receipt['selected_tests']) == expected
    if args.check_source:
        for name, sha in qualification['source_sha256_lf'].items():
            assert hashlib.sha256((ROOT / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Targeted body evidence verified: Windows 4, Linux 3; source=' + str(args.check_source))
