"""Check retained evidence only; no build, navigation or timing replay."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import re
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
q = json.loads((folder / 'qualification.json').read_text())
archive = folder / 'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive_sha256']
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for e in q['retention']['files']:
        raw = z.read(e['path'])
        assert len(raw) == e['bytes'] and hashlib.sha256(raw).hexdigest() == e['sha256']
    for name, path in q['reports'].items():
        r = json.loads(z.read(path))
        if name == 'before':
            assert not r['passed'] and len(r['selected_tests']) == 1
            assert 'frame=0' in z.read(path.replace('regression.json', 'tests.log')).decode()
            continue
        xml = ET.fromstring(z.read(path.replace('regression.json', 'tests.xml')))
        tests = {t.attrib['name']: t for t in xml.findall('.//testcase')}
        passed = {n for n, t in tests.items() if all(t.find(tag) is None for tag in ['failure', 'error', 'skipped'])}
        if name.startswith('initial-'):
            # Initial controller-only refusal expectation failed; never turn this
            # whole report green. Its other four direct contracts did pass.
            assert not r['passed'] and len(tests) == 5
            assert passed == {'rgn.velocity-envelope', 'rgn.reachable-velocity', 'rgn.physical-intents', 'rgn.ground-motion-corpus'}
        else:
            assert r['passed'] and len(tests) == len(passed) == 1
        if name.startswith('kernel-'):
            assert 'tangent_continuation_variants=108' in ''.join(xml.itertext())
        if name.startswith('controller-'):
            out = ''.join(xml.itertext())
            assert all(s in out for s in ['ordered_crossed_journeys=256', 'ordered_loop_start_variants=512', 'ordered_loop_journeys=100'])
    review = json.loads(z.read('review-linux/result.json'))
    assert len(review) == 9 and all(r['exit_code'] == 0 for r in review)
    assert sum(r['name'].endswith('-strict') for r in review) == 5
    memory = z.read('review-linux/memcheck.stderr').decode()
    assert all(s in memory for s in ['114 allocs, 114 frees', 'in use at exit: 0 bytes', 'ERROR SUMMARY: 0 errors'])
    for path in ['review-linux/matrix.stdout', 'windows-observers/matrix.stdout']:
        lines = z.read(path).decode().splitlines()
        assert len(lines) == 16 and all('stops=2' in line for line in lines)
    for prefix, suffix in [('windows-observers/', '-raw'), ('raw-linux/', '')]:
        for phase, expected in [('before', 59), ('after', 64)]:
            rows = [json.loads(l) for l in z.read(prefix + phase + suffix + '.stdout').decode().splitlines()]
            assert len(rows) == 64
            assert sum(bool(r['command_valid'] and r['envelope_valid'] and r['arrived']) for r in rows) == expected
    bench = json.loads(z.read('benchmark/regression.json'))
    assert bench['passed'] and set(bench['benchmarks']) == set(q['benchmarks'])
    for b in bench['benchmarks'].values():
        assert b['timing']['passed'] and b['timing']['reference_control']['passed']
        assert all(len(samples) == 8 for samples in b['samples'].values())
    profile = json.loads(z.read('profile/metadata.json'))
    assert profile['repetitions'] == 1024 and all(r['exit_code'] == 0 for r in profile['runs'])
    hot = z.read('profile/hotspots.stdout').decode()
    assert '# Total Lost Samples: 0' in hot and re.search(r'Samples: 126\s', hot)
    trace = list(csv.DictReader(io.StringIO(z.read('trace/trace.stdout').decode())))
    assert len(trace) == 6 and all(float(trace[-1][k]) == 0 for k in ['vx', 'vy', 'vz', 'ax', 'ay', 'az'])
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/' + name)).hexdigest() == sha
    assert profile['original_test_sha256'] == q['source_sha256']['native/tests/velocity_envelope_tests.cpp']
for name, sha in q['images'].items():
    assert hashlib.sha256((folder / name).read_bytes()).hexdigest() == sha
if args.check_source:
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
receipt = folder / 'cleanup.json'
if receipt.exists():
    cleanup = json.loads(receipt.read_text())
    assert cleanup['archive_sha256'] == q['archive_sha256']
    assert cleanup['removed_bytes'] == q['retention']['logical_bytes']
    assert set(cleanup['removed_paths']) == {e['path'] for e in q['retention']['files']}
print('Verified: five direct contracts/OS; 108 numerical variants, 16 retained lifecycle journeys and 64 raw kinematic journeys/OS; five strict units; Memcheck; two controlled benchmarks; native profile. No global closure.')
