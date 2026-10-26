from pathlib import Path
import argparse, hashlib, json, zipfile
parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
parser.add_argument('--check-references', action='store_true')
args = parser.parse_args()
base = Path(__file__).resolve().parent
root = base.parents[3]
sha = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
with zipfile.ZipFile(base / 'evidence.zip') as archive:
    records = json.loads(archive.read('members.json'))
    assert set(archive.namelist()) == set(records) | {'members.json'}
    for name, row in records.items():
        data = archive.read(name)
        assert len(data) == row['bytes'] and sha(data) == row['sha256'], name
    frozen = json.loads(archive.read('manifest-input.json'))
    assert frozen == q
assert q['permanent_variants'] == 24 and q['red_assertions'] == 48
assert q['strict']['passed'] and q['benchmarks']['passed']
assert all(row['passed'] for row in q['feedback'].values())
for host in ('windows', 'linux'):
    assert q['corpus'][host]['queries'] == 1536
    assert q['journeys'][host]['iteration_limit'] == 6  # retained failures, never a pass
    assert q['journeys'][host]['projected_curved_arrivals'] == 12
if args.check_source:
    for path, digest in q['sources'].items():
        assert sha((root / path).read_bytes().replace(b'\r\n', b'\n')) == digest, path
if args.check_references:
    for name, row in q['benchmarks']['retained_candidates'].items():
        path = row['path']
        if path.startswith('/mnt/c/') and root.drive:
            path = 'C:/' + path[len('/mnt/c/'):]
        assert sha(Path(path).read_bytes()) == row['sha256'], name
cleanup = json.loads((base / 'cleanup.json').read_text())
assert cleanup['confirmed_removed']
assert sha((base / 'connector.png').read_bytes()) == cleanup['visual_sha256']
print(f"Verified {len(records)} archive members; six linear limits remain open.")
