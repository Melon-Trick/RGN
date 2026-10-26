"""Verify retained evidence; --check-source additionally checks this checkout."""
from pathlib import Path
from zipfile import ZipFile
import hashlib, json, sys

base = Path(__file__).resolve().parent
root = base.parents[3]
sha = lambda b: hashlib.sha256(b).hexdigest()
q = json.loads((base / 'qualification.json').read_text())
assert sha((base / 'evidence.zip').read_bytes()) == q['archive_sha256']
with ZipFile(base / 'evidence.zip') as z:
    manifest = json.loads(z.read('members.json'))
    assert len(z.namelist()) == len(set(z.namelist())) == len(manifest) + 1
    assert set(z.namelist()) == {'members.json'} | {r['name'] for r in manifest}
    for row in manifest:
        content = z.read(row['name'])
        assert len(content) == row['bytes'] and sha(content) == row['sha256']
    assert sum(r['bytes'] for r in manifest) == q['raw_bytes']
    for name, hashes in q['sources'].items():
        assert sha(z.read('source-before/' + name)) == hashes['before']
        assert sha(z.read('source-after/' + name)) == hashes['after']
        if '--check-source' in sys.argv:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == hashes['normalized']
    load = lambda name: json.loads(z.read('runs/' + name))
    for name, path in q['feedback'].items():
        r = load(path)
        directory = 'runs/' + path.rsplit('/', 1)[0] + '/'
        tests = z.read(directory + 'tests.log')
        if name == 'red-windows':
            assert not r['passed'] and next(s for s in r['stages'] if s['name'] == 'build')['passed']
            for message, count in [(b'changed raster bounds must invalidate cached tile identity', 72),
                                   (b'changed bounds must match a freshly built stream in both directions', 72),
                                   (b'partial bounds change must replace only the authoritative tile', 24)]:
                assert tests.count(message) == count
            assert b'bounds identity baseline must be available' not in tests
        else:
            assert r['passed'] and all(s['passed'] for s in r['stages'])
            count = 24 if name.startswith('after-') else 9
            assert f'100% tests passed, 0 tests failed out of {count}'.encode() in tests
            if name.startswith('after-'):
                xml = z.read(directory + 'tests.xml')
                assert b'stream_bounds_cases=72' in xml and b'stream_partial_bounds_cases=24' in xml
            else:
                assert b'BUILD SUCCESSFUL' in z.read(directory + 'java.log')
    assert load('strict/results.json')['passed']
    c = load('corpus/classification.json')
    prior = root / 'test/benchmarks/reports/ground-stream-intent-20261026/evidence.zip'
    assert sha(prior.read_bytes()) == q['prior_corpus_sha256']
    with ZipFile(prior) as old:
        previous = json.loads(old.read('runs/classification.json'))
    assert all(a['summaries'] == b['summaries'] for a, b in zip(c['configurations'], previous['configurations'], strict=True))
    assert all(r['exit_code'] == 0 and not r['classifications'] for r in c['configurations'])
    memory = load('memory-configuration-final/report/regression.json')
    assert memory['passed'] and memory['memory'][0]['allocations'] == memory['memory'][0]['frees'] == 572871
    memlog = z.read('runs/memory-configuration-final/ground-build-configuration-memcheck.log')
    assert b'ERROR SUMMARY: 0 errors' in memlog and b'in use at exit: 0 bytes in 0 blocks' in memlog
    build = load('bench-build/regression.json')
    measured = load('bench-measure/regression.json')
    assert build['passed'] and build['changed'] == ['ground-streaming']
    assert len(build['links']) == 20 and all(r['reference'] == r['candidate'] for r in build['objects'].values())
    assert measured['passed'] and not measured['failures']
    assert len([s for s in measured['stages'] if s['name'].startswith('contract-')]) == 21
    assert measured['benchmarks']['ground-streaming']['internal_timer']['passed']
assert sha((base / 'bounds.png').read_bytes()) == q['image_sha256']
cleanup = json.loads((base / 'cleanup.json').read_text())
assert sha((base / 'cleanup.json').read_bytes().replace(b'\r\n', b'\n')) == q['cleanup_normalized_sha256']
assert cleanup['confirmed_removed'] and cleanup['linux']['confirmed_removed']
assert cleanup['windows_removed_bytes'] == sum(r['bytes'] for r in cleanup['windows_files']) == 12424063
assert cleanup['linux']['removed_bytes'] == sum(r['bytes'] for r in cleanup['linux']['removed']) == 11866377
assert cleanup['linux']['retained_benchmark'] == q['retained_benchmark']
print('Evidence verified: 96 scenarios/OS, historical contracts, ports, corpus, memory and bounded performance.')
