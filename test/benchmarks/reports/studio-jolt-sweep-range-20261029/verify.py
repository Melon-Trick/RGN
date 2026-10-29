"""Verify the retained isolated parent-object replay without rebuilding."""
import hashlib
import json
from pathlib import Path
import tarfile

report = Path(__file__).resolve().parent
q = json.loads((report / 'qualification.json').read_text())
archive = report / 'evidence.tar.xz'
assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive_sha256']
with tarfile.open(archive) as t:
    manifest = json.load(t.extractfile('MANIFEST.json'))
    for name, expected in manifest.items():
        data = t.extractfile(name).read()
        assert len(data) == expected['bytes']
        assert hashlib.sha256(data).hexdigest() == expected['sha256']
    before = t.extractfile('body-original.cpp').read()
    after = t.extractfile('body-guarded.cpp').read()
    assert after == before.replace(b'!displacement.finite() || !std::isfinite(travel)',
        b'!displacement.finite() || !std::isfinite(displacement.lengthSquared()) || !std::isfinite(travel)')
    assert hashlib.sha256(after).hexdigest() == q['guarded_source_sha256_lf']
    replay = json.load(t.extractfile('body-guard-replay.json'))
    for phase, expected in [('original', 1), ('guarded', 0)]:
        assert replay[phase + '-compile']['exit'] == 0
        assert replay[phase + '-link']['exit'] == 0
        assert replay[phase + '-test']['exit'] == expected
    log = t.extractfile('guarded-test.log').read().decode()
    assert 'body_contact_geometry=48 relative_pairs=96' in log
    assert 'body_query_center_overflows=12 unrepresentable_sweeps=84' in log
print('Verified isolated parent-object regression and guarded historical test.')
