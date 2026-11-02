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
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json']:saved[name]=json.loads(raw)
assert seen==set(index['files'])
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for result in q.values():
    assert result['ctests']==3 and result['final_ctests']==1 and result['categories']==5
    assert result['actual_frames']==486 and result['complete_stops']==6
    assert result['tracking_frames']==42 and result['stop_frames']==444
    assert 'physics_branch_tests.cpp' in result['final_rebuild']
    cases=result['cases'];assert len(cases)==len({tuple(c[:4]) for c in cases})==42
    assert sum(int(c[4]) for c in cases)==444 and sum(c[2]=='0' for c in cases)==6
    assert len(result['historical'])==3 and all(r['identical'] for r in result['historical'])
    assert len(result['csvs'])==2 and all(r['identical'] for r in result['csvs'])
assert q['windows']['old_lines']==11045 and q['linux']['old_lines']==11267
reviews=saved['review-qualified.json'];assert len(reviews)==8 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==4 and all(r['passed'] for r in formats)
for row in reviews:
    assert row['lf_sha256']==q['windows']['inputs'][row['source']]==q['linux']['inputs'][row['source']]
    assert any(f['source']==row['source'] and f['lf_sha256']==row['lf_sha256'] for f in formats)
assert all(saved['extraction.json'].values())
storage=json.loads((report/'storage.json').read_text())
assert storage['logical_bytes']<=16*1024*1024 and not storage['linux']['present']
print('Verified3 direct CTests/OS then1 final;42 cases/5 categories,486 real frames;old outputs/2 CSVs exact;8 reviews.')
