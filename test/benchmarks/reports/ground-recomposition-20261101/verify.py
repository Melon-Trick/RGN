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
summary=reviews=None
with tarfile.open(path,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes']
            assert hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name=='qualification.json':summary=json.loads(raw)
            if name=='review-qualified.json':reviews=json.loads(raw)
assert summary and len(summary)==2
for result in summary.values():
    assert result['ctests']==3 and result['round_trips']==5 and len(result['rows'])==5
    assert all(r['completed']=='1' for r in result['rows'])
    assert len(result['csv'])==2 and all(r['identical'] for r in result['csv'])
assert summary['windows']['rows']==summary['linux']['rows']
assert reviews and len(reviews)==4 and all(r['returncode']==0 for r in reviews)
print('Verified five recompositions,three CTests per OS,four reviews;two old CLI traces exact')
