from pathlib import Path
import argparse, hashlib, json, zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
parser.add_argument('--check-references', action='store_true')
parser.add_argument('--check-profile', action='store_true')
a = parser.parse_args()
base = Path(__file__).resolve().parent
root = base.parents[3]

def digest(stream):
    h = hashlib.sha256()
    size = 0
    while block := stream.read(1024 * 1024):
        h.update(block)
        size += len(block)
    return size, h.hexdigest()

def verify_archive(path):
    with zipfile.ZipFile(path) as z:
        records = json.loads(z.read('members.json'))
        assert set(z.namelist()) == set(records) | {'members.json'}
        for name, row in records.items():
            with z.open(name) as stream:
                assert digest(stream) == (row['bytes'], row['sha256']), name
        return records

def local(path):
    if path.startswith('/mnt/c/') and root.drive:
        return Path('C:/' + path[len('/mnt/c/'):])
    return Path(path)

q = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
records = verify_archive(base / 'evidence.zip')
with zipfile.ZipFile(base / 'evidence.zip') as z:
    assert json.loads(z.read('manifest-input.json')) == q
assert q['progress_variants'] == 1008
assert q['captured_steps'] == {'windows': 415, 'linux': 415}
assert q['strict']['passed'] and len(q['strict']['rows']) == 5
assert q['benchmarks']['passed'] and q['benchmarks']['absolute_guards'] == 21
assert len(q['benchmarks']['timing']) == 4
for host in ('windows', 'linux'):
    assert q['feedback'][host]['passed'] and len(q['feedback'][host]['selected_tests']) == 29
    assert q['corpus'][host]['queries'] == 1536
    assert q['journeys'][host] == dict(total=64, arrived=30, oversized_refusal=16,
        observation_refusal=18, iteration_limit=0, projected_compatible_arrivals=24)
for row in q['memory']:
    assert row['allocations'] == row['frees']
assert q['profile']['passed']
if a.check_source:
    for path, expected in q['sources'].items():
        value = (root / path).read_bytes().replace(b'\r\n', b'\n')
        assert hashlib.sha256(value).hexdigest() == expected, path
if a.check_references:
    for name, row in q['benchmarks']['retained_candidates'].items():
        with local(row['path']).open('rb') as stream:
            assert digest(stream)[1] == row['sha256'], name
raw = json.loads((base / 'raw-profile.json').read_text(encoding='utf-8'))
if a.check_profile:
    raw_path = root / raw['path']
    with raw_path.open('rb') as stream:
        assert digest(stream) == (raw['bytes'], raw['sha256'])
    verify_archive(raw_path)
cleanup = json.loads((base / 'cleanup.json').read_text(encoding='utf-8'))
assert cleanup['confirmed_removed']
for name, expected in cleanup['visuals'].items():
    data = (base / name).read_bytes()
    if name.endswith('.svg'):
        data = data.replace(b'\r\n', b'\n')
    assert hashlib.sha256(data).hexdigest() == expected
print(f'Verified {len(records)} members; 30 arrivals and 34 explicit refusals per OS; remaining open.')
