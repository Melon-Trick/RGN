"""Verify retained scoped evidence; no navigation test is launched here."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
p = Path(__file__).resolve().parent
q = json.loads((p / 'qualification.json').read_text())
packed = (p / 'evidence.tar.xz').read_bytes()
assert len(packed) == q['archive_bytes']
assert hashlib.sha256(packed).hexdigest() == q['archive_sha256']
assert hashlib.sha256((p / q['reference_report']).read_bytes()).hexdigest() == q['reference_report_sha256']
expected = {'rgn.kinematic-position', 'rgn.path-following', 'rgn.movement-controller',
            'rgn.controller-frontier', 'rgn.lab-ground-physics', 'rgn.editor-route-trace'}
with tarfile.open(fileobj=io.BytesIO(packed)) as a:
    def data(name):
        return a.extractfile(name).read()

    m = json.loads(data('MANIFEST.json'))
    assert set(a.getnames()) == set(m) | {'MANIFEST.json'}
    for name, value in m.items():
        b = data(name)
        assert len(b) == value['bytes'] and hashlib.sha256(b).hexdigest() == value['sha256'], name
    for name in q['nested_archives']:
        with tarfile.open(fileobj=io.BytesIO(data(name))) as inner:
            if 'MANIFEST.json' in inner.getnames():
                for child, value in json.loads(inner.extractfile('MANIFEST.json').read()).items():
                    assert hashlib.sha256(inner.extractfile(child).read()).hexdigest() == value['sha256']
    receipt = json.loads(data(q['windows_receipt']))
    assert receipt['passed'] and set(receipt['selected_tests']) == expected
    with tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz'))) as linux:
        receipt = json.loads(linux.extractfile(q['linux_receipt']).read())
        assert receipt['passed'] and set(receipt['selected_tests']) == expected
        memory = linux.extractfile('memory-filtered-step.log').read().decode()
        assert 'ERROR SUMMARY: 0 errors' in memory and 'in use at exit: 0 bytes' in memory
        assert 'filtered_step_progress_cases=36 geometric_refusals=48 limited_envelope_controls=36' in memory
        results = json.loads(linux.extractfile('results.json').read())
        assert results['memory-filtered-step']['exit'] == 0 and results['barrier-audit']['exit'] == 1
    assert not json.loads(data(q['red_receipt']))['passed']
    assert json.loads(data(q['green_receipt']))['passed']
    rejected = next(n for n in m if n.startswith('owner/capture-prototype/') and n.endswith('/regression.json'))
    assert not json.loads(data(rejected))['passed']
    for name in ['owner/review-final.json', 'owner/review-fixture-final.json']:
        assert all(x['exit'] == 0 for x in json.loads(data(name)).values())
    timing = json.loads(data('owner/paired-engine-results.json'))
    assert timing['passed'] and timing['benchmarks']['navigation-engine']['timing']['reference_control']['passed']
    recast = json.loads(data('owner/recast-comparison.json'))
    assert recast['before_arrivals'] == recast['after_arrivals'] == 24
    assert recast['route_fields_equal'] and not recast['lost']
    assert json.loads(data('owner/barrier-final.json'))['exit'] == 1
    for platform in ['windows', 'linux']:
        cases = q[platform + '_barrier']
        assert len(cases) == 12
        assert sum(x['state'] == '6' for x in cases.values()) == 7
        assert sum(x['state'] == '3' for x in cases.values()) == 5
if args.check_source:
    root = p.parents[3]
    for name, value in q['source_sha256_lf'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == value, name
print('Six direct tests per OS verified; broad capture rejected; physical box remains open.')
