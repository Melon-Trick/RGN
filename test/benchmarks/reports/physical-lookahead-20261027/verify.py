"""Retained proof checks only: never rebuild, navigate or remeasure timing."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import re
import xml.etree.ElementTree as ET
import zipfile

parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
folder=Path(__file__).resolve().parent;root=folder.parents[3]
q=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
direct={'rgn.velocity-envelope','rgn.reachable-velocity','rgn.physical-intents','rgn.movement-controller','rgn.ground-motion-corpus'}
modes={'rgn.controller-lookahead','rgn.controller-lookahead.hermite','rgn.controller-lookahead.catmull','rgn.controller-lookahead.natural'}
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    raw=z.read('MANIFEST.json');assert hashlib.sha256(raw).hexdigest()==q['retention']['manifest_sha256']
    manifest=json.loads(raw);assert len(manifest)==q['retention']['file_count']
    assert sum(e['bytes'] for e in manifest)==q['retention']['logical_bytes']
    for e in manifest:
        data=z.read(e['path']);assert len(data)==e['bytes'] and hashlib.sha256(data).hexdigest()==e['sha256']
    for name,path in q['reports'].items():
        report=json.loads(z.read(path))
        if name=='red-kernel':
            assert not report['passed'] and 'frame=0' in z.read(path.replace('regression.json','tests.log')).decode()
            continue
        xml=ET.fromstring(z.read(path.replace('regression.json','tests.xml')))
        tests={t.attrib['name']:t for t in xml.findall('.//testcase')}
        passed={n for n,t in tests.items() if all(t.find(tag) is None for tag in ['failure','error','skipped'])}
        if name=='consumers-windows':
            assert not report['passed'] and passed==direct and set(tests)==direct|{'rgn.controller-lookahead'}
        elif name=='consumers-linux':
            assert report['passed'] and passed==set(tests)==direct|{'rgn.controller-lookahead'}
            assert 'physical_lookahead_journeys=384' in ''.join(xml.itertext())
        elif name.startswith('modes-'):
            assert report['passed'] and passed==set(tests)==modes
            # Splitting independent families must not hide a slower aggregate:
            # the four-case scope also completes within the original 180 s wall gate.
            assert next(s for s in report['stages'] if s['name']=='tests')['elapsed_ms'] <= 180000
            assert sum(int(re.search(r'physical_lookahead_journeys=(\d+)', ''.join(t.itertext())).group(1)) for t in tests.values())==384
            assert all('stop_resume_cycles=192' in ''.join(t.itertext()) for t in tests.values())
        else:
            assert report['passed'] and passed=={'rgn.velocity-envelope'}
        if 'rgn.velocity-envelope' in passed:
            out=''.join(tests['rgn.velocity-envelope'].itertext())
            assert 'tangent_continuation_variants=216' in out and 'conditional_lattice_maximum_candidates=729' in out
    review=json.loads(z.read('final-validation/result.json'))
    assert all(r['exit_code']==0 for r in review['runs'])
    assert sum(r['name'].endswith('-strict') for r in review['runs'])==4
    preceding=json.loads(z.read('review-linux/result.json'))
    assert any(r['name']=='controller_lookahead_tests-strict' and r['exit_code']==0 for r in preceding['runs'])
    memory=z.read('final-validation/memory.stderr').decode()
    assert 'in use at exit: 0 bytes' in memory and 'ERROR SUMMARY: 0 errors' in memory
    heap=re.search(r'([\d,]+) allocs, ([\d,]+) frees',memory);assert heap and heap[1]==heap[2]
    for path in ['windows-raw.stdout','final-validation/raw.stdout']:
        rows=[json.loads(line) for line in z.read(path).decode().splitlines()]
        assert len(rows)==64 and all(r['command_valid'] and r['envelope_valid'] and r['arrived'] for r in rows)
    bench=json.loads(z.read('benchmark/regression.json'));assert bench['passed']
    assert set(bench['binary_controls'])=={'navigation-engine','avoidance'}
    for b in bench.get('benchmarks',{}).values():
        assert b['timing']['passed'] and b['timing']['reference_control']['passed']
        assert all(len(samples)==8 for samples in b['samples'].values())
    assert bench['inputs']['candidate_sdk_sha256']==review['sdk_sha256']
    configure=json.loads(z.read('configure-linux/result.json'));assert configure['passed']
    assert configure['scope'].startswith('Configure only;')
    certificate='inline bool permitsKinematicVelocity('
    name='native/internal/rgn/motion/constraints/kinematic_velocity_bounds.h'
    before=z.read('sources/before/'+name).decode();after=z.read('sources/after/'+name).decode()
    assert before[before.index(certificate):]==after[after.index(certificate):]
    red=json.loads(z.read('red-reconstructed/result.json'))
    assert all(r['exit_code']==r['expected_exit_code'] for r in red['runs'])
    assert 'frame=0' in z.read('red-reconstructed/red.stderr').decode()
    for name,sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/'+name)).hexdigest()==sha
    trace=list(csv.DictReader(io.StringIO(z.read('trace.stdout').decode())))
    assert len(trace)==6 and all(float(trace[-1][k])==0 for k in ['vx','vy','vz','ax','ay','az'])
assert hashlib.sha256((folder/'continuation.png').read_bytes()).hexdigest()==q['image_sha256']
if args.check_source:
    for name,sha in q['source_sha256'].items():
        assert hashlib.sha256((root/name).read_bytes().replace(b'\r\n',b'\n')).hexdigest()==sha,name
receipt=folder/'cleanup.json'
if receipt.exists():
    cleanup=json.loads(receipt.read_text())
    assert cleanup['archive_sha256']==q['archive_sha256']
    assert cleanup['removed_bytes']==q['retention']['logical_bytes'] and cleanup['removed_files']==q['retention']['file_count']
print('Verified: 216 numerical variants, 384 complete retained journeys/768 stop-resume cycles and 64 raw kinematic journeys per OS; five direct contracts, four families, strict5/memory/two benchmark controls. Stable retained-span lookahead only.')
