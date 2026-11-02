from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent;index=json.loads((report/'archive.json').read_text())
archive=report/index['archive'];assert archive.stat().st_size==index['bytes']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={};saved={};seen=set()
for name,item in index['files'].items():members.setdefault(item['member'],[]).append((name,item))
with tarfile.open(archive,'r:xz') as stream:
    for member in stream:
        assert member.isfile() and member.name in members
        raw=stream.extractfile(member).read()
        for name,item in members[member.name]:
            assert len(raw)==item['bytes'] and hashlib.sha256(raw).hexdigest()==item['sha256'],name
            seen.add(name)
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json','reference.json']:saved[name]=json.loads(raw)
assert seen==set(index['files'])
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for result in q.values():
    assert result['ctests']==1 and result['categories']==5
    assert result['frames']==462 and result['complete']==6 and result['moving_refusals']==24
    assert 'physics_branch_tests.cpp' in result['final_rebuild']
    cases=result['cases'];assert len(cases)==len({tuple(c[:4]) for c in cases})==30
    assert sum(int(c[4]) for c in cases)==462 and sum(c[2]=='0' for c in cases)==6
    assert result['historical']['identical'] and result['historical']['lines']==11400
reviews=saved['review-qualified.json'];assert len(reviews)==4 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==2 and all(r['passed'] for r in formats)
for row in reviews:
    assert row['lf_sha256']==q['windows']['inputs'][row['source']]==q['linux']['inputs'][row['source']]
    assert any(f['source']==row['source'] and f['lf_sha256']==row['lf_sha256'] for f in formats)
assert all(saved['extraction.json'].values())
assert saved['reference.json']['head'].startswith('053ebcd34')
storage=json.loads((report/'storage.json').read_text())
assert storage['logical_bytes']<=16*1024*1024 and not storage['linux']['present']
print('Verified retained reference;red Linux rebuilt with parent selection body;1 CTest/OS,30 cases/5 categories,462 real frames;11400 old lines exact/OS;4 reviews.')
