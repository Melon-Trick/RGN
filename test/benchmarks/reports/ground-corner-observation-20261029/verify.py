"""Check retained component evidence; never rerun or broaden navigation qualification."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
q = json.loads((report / 'qualification.json').read_text())
packed = (report / 'evidence.tar.xz').read_bytes()
assert len(packed) == q['archive_bytes']
assert hashlib.sha256(packed).hexdigest() == q['archive_sha256']
expected = {'rgn.kinematic-position', 'rgn.lab-ground-physics', 'rgn.path-following',
            'rgn.movement-controller', 'rgn.controller-frontier',
            'rgn.lab-procedural-hills', 'rgn.editor-route-trace'}
with tarfile.open(fileobj=io.BytesIO(packed)) as archive:
    def data(name):
        return archive.extractfile(name).read()

    manifest = json.loads(data('MANIFEST.json'))
    assert {m.name for m in archive.getmembers()} == set(manifest) | {'MANIFEST.json'}
    for name, value in manifest.items():
        b = data(name)
        assert len(b) == value['bytes'] and hashlib.sha256(b).hexdigest() == value['sha256'], name
    for name in q['nested_archives']:
        with tarfile.open(fileobj=io.BytesIO(data(name))) as nested:
            if 'MANIFEST.json' in nested.getnames():
                for child, value in json.loads(nested.extractfile('MANIFEST.json').read()).items():
                    b = nested.extractfile(child).read()
                    assert hashlib.sha256(b).hexdigest() == value['sha256'], (name, child)
    windows = json.loads(data(q['windows_receipt']))
    assert windows['passed'] and set(windows['selected_tests']) == expected
    with tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz'))) as linux:
        receipt = json.loads(linux.extractfile(q['linux_receipt']).read())
        assert receipt['passed'] and set(receipt['selected_tests']) == expected
        memory = linux.extractfile('memory-kernel.log').read().decode()
        assert 'ERROR SUMMARY: 0 errors' in memory and 'in use at exit: 0 bytes' in memory
        results = json.loads(linux.extractfile('results.json').read())
        assert results['barrier-audit']['exit'] == 1
    for role in ['reference', 'candidate']:
        prefix = 'owner/legacy-' + role + '-run/'
        receipt_name = next(n for n in manifest if n.startswith(prefix) and n.endswith('/regression.json'))
        receipt = json.loads(data(receipt_name))
        assert receipt['passed'] and receipt['tests'] == 3
        cases = ET.fromstring(data(receipt_name.rsplit('/', 1)[0] + '/tests.xml')).findall('.//testcase')
        assert len(cases) == 3 and all(c.find('failure') is None for c in cases)
    review = json.loads(data('owner/review-final.json'))
    assert len(review) == 6 and all(x['exit'] == 0 for x in review.values())
    timing = json.loads(data('owner/paired-engine-results.json'))
    assert timing['passed'] and timing['benchmarks']['navigation-engine']['timing']['reference_control']['passed']
    recast = json.loads(data('owner/recast-comparison.json'))
    assert recast['before_arrivals'] == recast['after_arrivals'] == 24
    assert recast['all_32_route_arrays_identical'] and not recast['lost']
    assert json.loads(data('owner/windows-barrier-final.json'))['exit'] == 1
    for platform in ['windows', 'linux']:
        assert q[platform + '_flat']['arrivals'] == 24 and q[platform + '_flat']['holds'] == 768
        assert len(q['barrier'][platform]) == 12
        assert sum(x['terminal_state'] == 6 for x in q['barrier'][platform]) == 7
        assert sum(x['terminal_state'] == 3 for x in q['barrier'][platform]) == 5
if args.check_source:
    root = report.parents[3]
    for name, value in q['source_sha256_lf'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == value, name
print('Retained component evidence verified; raised-box journeys remain unqualified.')
