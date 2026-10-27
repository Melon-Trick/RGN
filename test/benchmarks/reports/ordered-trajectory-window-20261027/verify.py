"""Verify the scoped evidence without rebuilding or running navigation."""
from pathlib import Path
import argparse
import hashlib
import json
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
    for name, path in q['reports'].items():
        result = json.loads(z.read(path))
        assert result['passed'] == (name != 'before')
        assert len(result['selected_tests']) == (8 if name in ('windows', 'linux') else 2)
        if name in ('windows', 'linux', 'final-windows'):
            xml = z.read(path.replace('regression.json', 'tests.xml')).decode()
            assert 'ordered_loop_start_variants=512' in xml
            assert 'ordered_loop_journeys=100' in xml
    for host in ('windows', 'linux'):
        for label, count in [('wide', 16), ('journeys', 64), ('near', 32)]:
            rows = [json.loads(x) for x in z.read(f'probes-{host}/{label}.stdout').decode().splitlines()]
            assert len(rows) == count
            if label == 'wide':
                assert all(r['first_observation_valid'] and not r['premature_arrival'] for r in rows)
            else:
                assert all(r['valid'] and r['arrived'] and r['max_distance'] > r['scale'] for r in rows)
    before = [json.loads(x) for x in z.read('wide-before.jsonl').decode().splitlines()]
    assert len(before) == 16 and sum(r['premature_arrival'] for r in before) == 6
    strict = json.loads(z.read('strict/result.json'))
    assert len(strict) == 3 and all(r['exit_code'] == 0 for r in strict)
    memory = z.read('probes-linux/near-memcheck.stderr').decode()
    assert '1,826 allocs, 1,826 frees' in memory
    assert 'in use at exit: 0 bytes' in memory and 'ERROR SUMMARY: 0 errors' in memory
    actions = [json.loads(x.split('=', 1)[1]) for x in z.read('historical/replay.stdout').decode().splitlines() if x.startswith('action_journey=')]
    assert len(actions) == 2 and {r['phase'] for r in actions} == {0, 1}
    assert all(r['state'] == 5 and r['steps'] == 4641 and r['executions'] == r['acknowledged'] == 1 for r in actions)
    bench = json.loads(z.read('benchmark/regression.json'))
    assert bench['passed'] and set(bench['benchmarks']) == {'path-following', 'navigation-engine'}
    assert all(s['exit_code'] == 0 for s in bench['stages'])
    for b in bench['benchmarks'].values():
        assert b['timing']['passed'] and b['timing']['reference_control']['passed']
        assert all(len(v) == 8 for v in b['samples'].values())
    profile = json.loads(z.read('profile/metadata.json'))
    assert all(r['exit_code'] == 0 for r in profile['runs'])
    assert profile['renderer_commit'] == 'd9fcc272b6a08c3e3e5b7919040f0ab5f8952d65'
    assert 'Total Lost Samples: 0' in z.read('profile/hotspots.stdout').decode()
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/' + name).replace(b'\r\n', b'\n')).hexdigest() == sha
    for item in q['retention']['files']:
        assert hashlib.sha256(z.read(item['archive_entry'])).hexdigest() == item['sha256']
cleanup_path = folder / 'cleanup.json'
if cleanup_path.exists():
    cleanup = json.loads(cleanup_path.read_text())
    assert cleanup['archive_sha256'] == q['archive_sha256']
    assert cleanup['removed_bytes'] == sum(r['bytes'] for r in q['retention']['files'])
    assert set(cleanup['removed_paths']) == {r['path'] for r in q['retention']['files']}
if args.check_source:
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == sha, name
print('Verified: 512 loop starts + 100 retained journeys/OS; eight direct tests/OS; strict, memory, two Ground journeys, two controlled benchmarks and scoped profile.')
