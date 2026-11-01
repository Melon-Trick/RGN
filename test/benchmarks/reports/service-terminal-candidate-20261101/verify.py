from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());archive=report/index['archive']
assert archive.stat().st_size==index['bytes'] and hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={};saved={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
with tarfile.open(archive,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json']:saved[name]=json.loads(raw)
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for platform,result in q.items():
    assert result['ctests']==3 and result['categories']==5 and result['sequences']==6
    assert result['complete_frames']==432 and result['frames']==462 and result['moving_refusals']==30
    assert 'physics_branch_tests.cpp' in result['final_rebuild']
    cases=result['cases'];assert len(cases)==len({tuple(c[:5]) for c in cases})==66
    assert sum(int(c[5]) for c in cases)==462
    assert sum(c[2]=='0' for c in cases)==6 and sum(c[4]=='1' for c in cases)==30
    for scale,turn,category,wrong,late,frames,work in cases:
        assert int(work)>0 and (wrong=='0' or category=='3')
        assert int(frames)==72 if category=='0' else (0<int(frames)<72 if late=='1' else frames=='0')
    assert len(result['historical'])==3 and all(row['identical'] for row in result['historical'])
    assert len(result['csvs'])==2 and all(row['identical'] for row in result['csvs'])
reviews=saved['review-qualified.json'];assert len(reviews)==8 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==4 and all(r['passed'] for r in formats)
for r in reviews:
    assert r['lf_sha256']==q['windows']['inputs'][r['source']]==q['linux']['inputs'][r['source']]
    assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
assert all(saved['extraction.json'].values())
print('Verified3 direct CTests/OS,66 cases/5 categories,6 full sequences,30 moving refusals,462 real frames;old outputs/2 CSVs exact;8 reviews.')
