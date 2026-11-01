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
saved = {}
with tarfile.open(path, 'r:xz') as stream:
    for member in stream:
        raw = stream.extractfile(member).read()
        for name, entry in members[member.name]:
            assert len(raw) == entry['bytes']
            assert hashlib.sha256(raw).hexdigest() == entry['sha256'], name
            if name in ['qualification.json','review-qualified.json','extraction.json','format.json']:
                saved[name] = json.loads(raw)
summary = saved['qualification.json']
assert set(summary) == {'windows','linux'}
for result in summary.values():
    assert result['ctests'] == 3 and result['cases'] == 30
    assert result['categories'] == 5 and result['applications'] == 6
    assert len(result['rows']) == 3 and all(r['identical'] for r in result['rows'])
    assert len(result['csvs']) == 2 and all(r['identical'] for r in result['csvs'])
    cases = result['cases_observed']
    assert len(cases) == len({tuple(c[:3]) for c in cases}) == 30
    assert sum(int(c[3]) for c in cases) == 6
    assert all(int(c[3]) == (c[2] == '0') and int(c[4]) > 0 for c in cases)
reviews = saved['review-qualified.json']
assert len(reviews) == 6 and all(r['returncode'] == 0 for r in reviews)
formats = saved['format.json']
assert len(formats) == 3 and all(r['passed'] for r in formats)
for r in reviews:
    assert r['lf_sha256'] == summary['windows']['inputs'][r['source']]
    assert r['lf_sha256'] == summary['linux']['inputs'][r['source']]
    assert any(f['source'] == r['source'] and f['lf_sha256'] == r['lf_sha256'] for f in formats)
assert saved['extraction.json']['existing_captured_preparation_unchanged']
print('Verified 3 CTests/OS, 30 variants/5 categories/6 real applications per OS; old outputs and 2 CSVs exact; 6 reviews.')
