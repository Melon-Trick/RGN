"""Verify bounded crossing/cursor evidence, without rebuilding or navigating."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import zipfile

p = argparse.ArgumentParser()
p.add_argument('--check-source', action='store_true')
args = p.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
q = json.loads((folder / 'qualification.json').read_text())
archive = folder / 'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive_sha256']
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for name, path in q['reports'].items():
        report = json.loads(z.read(path))
        assert report['passed'] == (not name.startswith('before-'))
        assert len(report['selected_tests']) == (1 if name.startswith('before-') else 4)
        log = z.read(path.replace('regression.json', 'tests.log')).decode()
        if name.startswith('before-'):
            assert 'mode=9 returning=0 reversed=0 scale=4 reach=8 perturbed=0 vertical=0' in log
        else:
            xml = z.read(path.replace('regression.json', 'tests.xml')).decode()
            assert all(text in xml for text in ['ordered_crossed_journeys=256', 'ordered_loop_start_variants=512', 'ordered_loop_journeys=100'])
    strict = json.loads(z.read('final-linux/result.json'))
    assert len(strict) == 3 and all(r['exit_code'] == 0 for r in strict)
    assert sum(r['name'] == 'strict' for r in strict) == 2
    before = z.read('before-case/diagnose.stderr').decode()
    after = z.read('diagnose.stderr').decode()
    assert 'step=4095 valid=1 reached=0' in before and 'reached=1' not in before
    assert 'step=951 valid=1 reached=1' in after
    assert re.search(r'step=951 .*velocity=0,0', after)
    memory = json.loads(z.read('memory/result.json'))
    assert all(r['exit_code'] == 0 for r in memory['runs'])
    log = z.read('memory/memcheck.stderr').decode()
    assert '40 allocs, 40 frees' in log and 'in use at exit: 0 bytes' in log and 'ERROR SUMMARY: 0 errors' in log
    rejected = json.loads(z.read('chord-prototype/result.json'))
    assert rejected['runs'][-1]['name'] == 'ground' and rejected['runs'][-1]['exit_code'] == 1
    assert 'external reserved replan lost a feasible trajectory: 4' in z.read('chord-prototype/ground.stderr').decode()
    accepted = json.loads(z.read('branch-projection-prototype/result.json'))
    assert all(r['exit_code'] == 0 for r in accepted['runs'])
    bench = json.loads(z.read('benchmark/regression.json'))
    assert bench['passed'] and set(bench['benchmarks']) == {'navigation-engine'}
    assert bench['inputs']['candidate_sdk_sha256'] == memory['sdk_sha256']
    b = bench['benchmarks']['navigation-engine']
    assert b['timing']['passed'] and b['timing']['reference_control']['passed']
    assert all(len(v) == 8 for v in b['samples'].values())
    assert all(r['exit_code'] == 0 for r in bench['stages'])
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/' + name).replace(b'\r\n', b'\n')).hexdigest() == sha
    for item in q['retention']['files']:
        raw = z.read(item['path'])
        assert len(raw) == item['bytes'] and hashlib.sha256(raw).hexdigest() == item['sha256']
cleanup = folder / 'cleanup.json'
if cleanup.exists():
    c = json.loads(cleanup.read_text())
    assert c['archive_sha256'] == q['archive_sha256']
    assert c['removed_bytes'] == q['retention']['logical_bytes']
    assert set(c['removed_paths']) == {r['path'] for r in q['retention']['files']}
if args.check_source:
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Verified: 256 completed crossing/return journeys per OS, four direct contracts per OS, two strict units, fixed-case Memcheck and one controlled benchmark. Cursor item qualified in its admitted-path contract.')
