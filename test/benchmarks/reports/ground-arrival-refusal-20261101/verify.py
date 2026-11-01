from pathlib import Path
import hashlib
import json
import tarfile

report = Path(__file__).resolve().parent
index = json.loads((report/'archive.json').read_text())
path = report/index['archive']
assert path.stat().st_size == index['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == index['sha256']
members = {}
for name, entry in index['files'].items():
    members.setdefault(entry['member'], []).append((name, entry))
summary = reviews = None
with tarfile.open(path, 'r:xz') as stream:
    for member in stream:
        raw = stream.extractfile(member).read()
        for name, entry in members[member.name]:
            assert len(raw) == entry['bytes']
            assert hashlib.sha256(raw).hexdigest() == entry['sha256'], name
            if name == 'qualification.json':
                summary = json.loads(raw)
            if name == 'review-final/results.json':
                reviews = json.loads(raw)
assert summary and len(summary) == 2
for result in summary.values():
    assert result['ctests'] == 3 and result['source_causes'] == 30
    assert result['quota_causes'] == 6 and result['arrival_source_refusals'] == 6
    assert result['physical_reserved_stops'] == 432 and result['journeys'] == 2
    assert len(result['csv']) == 2 and all(r['identical'] for r in result['csv'])
assert reviews and len(reviews) == 6 and all(r['returncode'] == 0 for r in reviews)
print('Verified three CTests,36 preparation causes,two unchanged CLI journeys per OS;six reviews')
