from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent;index=json.loads((report/'archive.json').read_text())
archive=report/index['archive'];assert archive.stat().st_size==index['bytes']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={};saved={}
for name,item in index['files'].items():members.setdefault(item['member'],[]).append((name,item))
with tarfile.open(archive,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,item in members[member.name]:
            assert len(raw)==item['bytes'] and hashlib.sha256(raw).hexdigest()==item['sha256'],name
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json']:saved[name]=json.loads(raw)
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for result in q.values():
    assert result['ctests']==3 and result['final_ctests']==1 and result['categories']==5
    assert result['frames']==462 and result['sequences']==6 and result['moving_refusals']==30
    assert result['slot_checks']==24 and len(result['slot_contexts'])==6
    assert result['same_work_and_frames_as_frozen'] and 'physics_branch_tests.cpp' in result['final_rebuild']
    cases=result['cases'];assert len(cases)==len({tuple(c[:5]) for c in cases})==66
    assert sum(int(c[5]) for c in cases)==462 and sum(c[2]=='0' for c in cases)==6
    assert len(result['historical'])==3 and all(r['identical'] for r in result['historical'])
    assert len(result['csvs'])==2 and all(r['identical'] for r in result['csvs'])
reviews=saved['review-qualified.json'];assert len(reviews)==10 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==5 and all(r['passed'] for r in formats)
for row in reviews:
    assert row['lf_sha256']==q['windows']['inputs'][row['source']]==q['linux']['inputs'][row['source']]
    assert any(f['source']==row['source'] and f['lf_sha256']==row['lf_sha256'] for f in formats)
assert all(saved['extraction.json'].values())
print('Verified3 direct CTests/OS then1 final;66 cases/5 categories,24 slot checks,462 real frames;frozen work/frames and old outputs/2 CSVs exact;10 reviews.')
