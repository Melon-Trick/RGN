from pathlib import Path
import hashlib,json,tarfile

report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text()); archive=report/index['archive']
assert archive.stat().st_size==index['bytes']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={}; saved={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
with tarfile.open(archive,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json']:
                saved[name]=json.loads(raw)
qualification=saved['qualification.json']; assert set(qualification)=={'windows','linux'}
for result in qualification.values():
    assert result['ctests']==6 and result['categories']==5 and result['accepted']==18
    assert result['final_ctests']==2 and 'driven_motion_tests.cpp' in result['final_rebuild']
    assert result['only_final_change_unused_include']
    cases=result['cases']; assert len(cases)==len({tuple(c[:3]) for c in cases})==30
    assert sum(c[3]=='1' for c in cases)==18 and all(c[4]=='7' for c in cases)
    assert all(c[3]==('1' if int(c[2])<3 else '0') for c in cases)
    assert len(result['historical'])==6 and all(row['identical'] for row in result['historical'])
reviews=saved['review-qualified.json']; assert len(reviews)==6 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json']; assert len(formats)==3 and all(r['passed'] for r in formats)
for row in reviews:
    name=row['source']; digest=row['lf_sha256']
    assert digest==qualification['windows']['inputs'][name]==qualification['linux']['inputs'][name]
    assert any(f['source']==name and f['lf_sha256']==digest for f in formats)
assert all(saved['extraction.json'].values())
print('Verified six direct CTests per OS, thirty cases/five categories, exact old outputs, six source reviews and unchanged extracted body.')
