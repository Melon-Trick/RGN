from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());path=report/index['archive']
assert path.stat().st_size==index['bytes'] and hashlib.sha256(path.read_bytes()).hexdigest()==index['sha256']
members={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
summary=None
with tarfile.open(path,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name=='qualification.json':summary=json.loads(raw)
assert summary and all(r['bodies']==15 and r['ctests']==5 and r['python_tests']==17 for r in summary.values())
print('Verified:five CTests,15 bodies,17 exact Python scope tests per OS')
