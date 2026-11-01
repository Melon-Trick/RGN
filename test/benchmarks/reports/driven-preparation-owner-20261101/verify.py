from pathlib import Path
import hashlib
import json
import tarfile

report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());path=report/index['archive']
assert path.stat().st_size==index['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest()==index['sha256']
members={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
summary=reviews=extraction=None
with tarfile.open(path,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name=='qualification.json':summary=json.loads(raw)
            if name=='review-qualified.json':reviews=json.loads(raw)
            if name=='extraction.json':extraction=json.loads(raw)
assert summary and len(summary)==2
for result in summary.values():
    assert result['ctests']==2 and result['substitution_variants']==30 and result['categories']==5
    assert sum(row['old_lines'] for row in result['rows'])==36
    assert all(row['identical'] for row in result['rows'])
assert reviews and len(reviews)==8 and all(row['returncode']==0 for row in reviews)
assert extraction and extraction['whitespace_normalized_body_equal']
print('Verified two CTests,30 substitutions per OS,eight reviews;36 old value lines exact')
