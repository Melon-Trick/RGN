from pathlib import Path
import argparse
import hashlib
import json
import zipfile

here = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument('--current', action='store_true')
args = parser.parse_args()
manifest = json.loads((here / 'manifest.json').read_text(encoding='utf-8'))
assert hashlib.sha256((here / 'evidence.zip').read_bytes()).hexdigest() == manifest['archive_sha256']
with zipfile.ZipFile(here / 'evidence.zip') as archive:
    assert sorted(archive.namelist()) == sorted(e['path'] for e in manifest['entries'])
    for entry in manifest['entries']:
        raw = archive.read(entry['path'])
        assert len(raw) == entry['bytes'] and hashlib.sha256(raw).hexdigest() == entry['sha256']
    for platform in ('windows', 'linux'):
        prefix = 'guidance-range-' + platform + '/'
        names = [n for n in archive.namelist() if n.startswith(prefix) and n.endswith('/regression.json')]
        assert len(names) == 1
        result = json.loads(archive.read(names[0]))
        assert result['passed'] and result['tests'] == 1
        assert result['selection']['tests'] == ['stationary-ground-guidance']
        junit = [n for n in archive.namelist() if n.startswith(prefix) and n.endswith('/tests.xml')]
        assert len(junit) == 1 and b'physical-center range variants=30' in archive.read(junit[0])
        comparison = json.loads(archive.read('after-' + platform + '.json'))
        production = [n for n in comparison['rebuilt'] if n.startswith('native/CMakeFiles/')]
        assert len(production) == 8 and set(production) <= set(comparison['identical'])
    reviews = json.loads(archive.read('guidance-review/summary.json'))
    assert len(reviews) == 2 and all(r['returncode'] == 0 for r in reviews)
    if args.current:
        current = here.parents[3] / 'modules/rgn-engine/tests/stationary_ground_guidance_tests.cpp'
        assert current.read_bytes().replace(b'\r\n', b'\n') == archive.read('guidance-test-after.cpp').replace(b'\r\n', b'\n')
print('Verified: one direct CTest per OS;30 range variations;strict/cognitive reviews;unchanged SDK objects.')
