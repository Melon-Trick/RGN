from pathlib import Path
import hashlib
import json
import lzma
import tarfile

report = Path(__file__).resolve().parent
root = report.parents[3]
index = json.loads((report / 'archive.json').read_text())
archive = report / index['archive']
assert archive.stat().st_size == index['bytes']
assert hashlib.sha256(archive.read_bytes()).hexdigest() == index['sha256']
needed = {}
for name, entry in index['files'].items():
    needed.setdefault(entry['member'], []).append((name, entry))
retained = {}
with tarfile.open(archive, 'r:xz') as stream:
    for member in stream:
        raw = stream.extractfile(member).read()
        for name, entry in needed[member.name]:
            assert len(raw) == entry['bytes'], name
            assert hashlib.sha256(raw).hexdigest() == entry['sha256'], name
            if name.endswith('/results.json') or name == 'comparison.json':
                retained[name] = raw
comparison = json.loads(retained['comparison.json'])
assert comparison['exact_journeys'] == 96 and comparison['exact_old_test_outputs'] == 6
requests = {}
for platform in ['windows', 'linux']:
    rows = json.loads(retained[f'verified-journeys-{platform}/results.json'])
    assert len(rows) == 48
    for row in rows:
        assert row['returncode'] == 0
        assert row['metrics']['outward'] == row['metrics']['returning'] == '1'
        ref = row['csv_reference']
        target = root / ref['report'].replace('\\', '/')
        requests.setdefault(target, {}).setdefault(ref['member'], []).append((row, ref))
for target, members in requests.items():
    prior = json.loads((target / 'archive.json').read_text())
    path = target / prior['archive']
    assert hashlib.sha256(path.read_bytes()).hexdigest() == prior['sha256']
    found = set()
    with tarfile.open(path, 'r:xz') as stream:
        for member in stream:
            if member.name not in members:
                continue
            packed = stream.extractfile(member).read()
            raw = lzma.decompress(packed)
            for row, ref in members[member.name]:
                assert hashlib.sha256(packed).hexdigest() == ref['packed_sha256']
                assert len(raw) == row['csv_bytes']
                assert hashlib.sha256(raw).hexdigest() == row['csv_sha256']
            found.add(member.name)
    assert found == set(members)
print('Verified retained evidence and96 canonical journey CSVs')
