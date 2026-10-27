"""Verify admission evidence and retain the failing ordered-window scope."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
folder = Path(__file__).parent
root = folder.resolve().parents[3]
q = json.loads((folder / 'qualification.json').read_text())
archive = folder / 'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive_sha256']
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for name, receipt in q['reports'].items():
        result = json.loads(z.read(receipt['path']))
        assert result['passed'] == (name != 'before')
        assert result['selected_tests'] == receipt['selected_tests']
        count = 6 if name.startswith('after-') else 3 if name == 'final-windows' else 2 if name == 'before' else 1
        assert len(result['selected_tests']) == count
    for host in ('windows', 'linux'):
        xml = z.read(q['reports']['after-' + host]['path'].replace('regression.json', 'tests.xml')).decode()
        assert 'semantic_boundary_variants=192' in xml
        assert 'ordered_crossing_pairs=48' in xml
        assert 'curved_crossing_variants=36' in xml
    a = z.read('observers-linux/reference.bin')
    b = z.read('observers-linux/candidate.bin')
    assert a == b and len(a) == 96 * (20 + 136 * (18 * 4 + 16 + 3)) == 1190016
    observer = json.loads(z.read('observers-linux/result.json'))
    assert observer['ordinary_records'] == 13056 and observer['float_fields'] == 235008
    rows = [json.loads(x) for x in z.read('observers-linux/wide-window.jsonl').decode().splitlines()]
    assert len(rows) == 16 and all(x['first_observation_valid'] for x in rows)
    assert sum(x['premature_arrival'] for x in rows) == 6
    assert q['known_open']['qualified'] is False
    initial = json.loads(z.read('strict/result.json'))
    final = json.loads(z.read('strict-final/result.json'))
    assert len(initial) == 4 and all(x['exit_code'] == 0 for x in initial[:3])
    assert initial[3]['exit_code'] == 1 and len(final) == 1 and final[0]['exit_code'] == 0
    assert q['strict'] == initial[:3] + final
    for name, count in [('path-following', '2,108'), ('provider-link-motion', '60,518')]:
        log = z.read('memory/' + name + '.log').decode()
        assert f'{count} allocs, {count} frees' in log
        assert 'in use at exit: 0 bytes' in log and 'ERROR SUMMARY: 0 errors' in log
    benchmark = json.loads(z.read('benchmark/regression.json'))
    absolute = [x for x in benchmark['stages'] if x['name'].startswith('absolute-')]
    assert len(absolute) == 2 and all(x['exit_code'] == 0 for x in absolute)
    entry = benchmark['benchmarks']['path-following']
    assert all(len(x) == 8 for x in entry['samples'].values())
    assert benchmark['passed'] is False and entry['timing']['passed'] is False
    assert entry['timing']['verdict'] == 'inconclusive'
    assert entry['timing']['candidate_within_limit'] is True
    assert entry['timing']['reference_control']['passed'] is False
    assert hashlib.sha256(z.read('reference/follower-before.o')).hexdigest() == benchmark['inputs']['old_owner_sha256']
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/' + name).replace(b'\r\n', b'\n')).hexdigest() == sha
cleanup = json.loads((folder / 'cleanup.json').read_text())
assert cleanup['archive_sha256'] == q['archive_sha256']
assert cleanup['logical_bytes_before'] - cleanup['logical_bytes_after'] == cleanup['removed_bytes']
assert sum(x['bytes'] for x in cleanup['retired']) == cleanup['removed_bytes']
with zipfile.ZipFile(archive) as z:
    for item in cleanup['retired']:
        assert hashlib.sha256(z.read(item['archive_entry'])).hexdigest() == item['sha256']
if args.check_source:
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Verified admission: 192 variants/OS, six direct contracts/OS, strict and two memory checks; '
      '13056 ordinary commands bit-identical. Six premature arrivals and inconclusive timing remain open.')
