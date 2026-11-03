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
    before, after = [json.loads(archive.read(name + '.json')) for name in ('before', 'after')]
    classification = json.loads(archive.read('classification.json'))
    assert len(before) == 164 and len(after) == 165 and set(before) < set(after)
    assert set(after) - set(before) == set(classification['added']) and not classification['removed']
    assert len(classification['added']) == 1
    assert 'RGN_DRIVEN_STEP_RECEIPT_INIT' in classification['added'][0]
    for platform in ('windows', 'linux'):
        command = json.loads(archive.read(platform + '/command.json'))
        assert command['returncode'] == command['audit_returncode'] == 0
        matches = [n for n in archive.namelist() if n.startswith(platform + '/') and n.endswith('/python-test_numeric_default_audit.log')]
        assert len(matches) == 1 and b'Ran 16 tests' in archive.read(matches[0])
    if args.current:
        root = here.parents[3]
        assert json.loads((root / 'config/numeric-defaults-baseline.json').read_text(encoding='utf-8')) == after
        header = (root / 'modules/rgn-engine/include/rgn/native_api.h').read_bytes().replace(b'\r\n', b'\n')
        assert hashlib.sha256(header).hexdigest() == classification['native_header_normalized_sha256']
print('Verified: one structural ABI initializer classified;165 entries;16 exact Python tests per OS.')
