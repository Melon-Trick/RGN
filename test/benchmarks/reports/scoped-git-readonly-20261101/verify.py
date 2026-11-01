from pathlib import Path
import hashlib
import json
import tarfile

report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text())
path=report/index['archive']
assert path.stat().st_size==index['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest()==index['sha256']
members={}
for name,entry in index['files'].items():
    members.setdefault(entry['member'],[]).append((name,entry))
summary=None
with tarfile.open(path,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes']
            assert hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name=='qualification.json':summary=json.loads(raw)
assert summary and len(summary)==2
for row in summary.values():
    assert row['tests']=={'test_development_inventory':8,'test_development':22}
    assert row['index_unchanged']
print('Verified 30 targeted Python tests per OS; two real read-only probes')
