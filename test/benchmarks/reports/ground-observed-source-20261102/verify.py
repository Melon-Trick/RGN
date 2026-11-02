from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent;index=json.loads((report/'archive.json').read_text())
archive=report/index['archive'];assert archive.stat().st_size==index['bytes'] and hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={};saved={};seen=set()
for name,item in index['files'].items():members.setdefault(item['member'],[]).append((name,item))
with tarfile.open(archive,'r:xz') as stream:
 for member in stream:
  assert member.isfile() and member.name in members
  raw=stream.extractfile(member).read()
  for name,item in members[member.name]:
   assert len(raw)==item['bytes'] and hashlib.sha256(raw).hexdigest()==item['sha256'],name
   seen.add(name)
   if name in ['qualification.json','review-qualified.json','format.json','layout.json','render.json','figure-input.json']:saved[name]=json.loads(raw)
assert seen==set(index['files'])
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for r in q.values():
 assert r['ctests']==1 and r['journeys']==60 and r['categories']==5
 assert r['source_refusals']==24 and r['completions']==36 and r['frames']==5881 and r['extra_physics_steps']==6
 assert r['historical_identical'] and r['old_lines']==12204 and r['red_source_witness']
 assert len(r['cases'])==30 and len({tuple(c[:3]) for c in r['cases']})==30
 assert sum(sum(map(int,c[3:6])) for c in r['cases'])==5881
 assert sum(int(c[3]) for c in r['cases'])==3245 and sum(int(c[4]) for c in r['cases'])==2630
 assert r['final_rebuild'] and r['world_attempt_rebuild']
reviews=saved['review-qualified.json'];formats=saved['format.json']
assert len(reviews)==10 and all(r['returncode']==0 for r in reviews)
assert len(formats)==5 and all(r['passed'] for r in formats)
for r in reviews:
 assert r['lf_sha256']==q['windows']['inputs'][r['source']]==q['linux']['inputs'][r['source']]
 assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
assert [r['bytes'] for r in saved['layout.json']]==[1424,1424]
assert saved['layout.json'][1]['source_lf_sha256']==q['windows']['inputs']['test/lab/src/physics/world_attempt.h']
figure=saved['figure-input.json']
for platform,r in q.items():
 assert figure[platform]['cases']==[[c[2],c[1],'0' if c[2]=='0' else '1'] for c in r['cases']]
render=saved['render.json'];assert render['returncode']==0
assert render['png_sha256']==hashlib.sha256((report/'source.png').read_bytes()).hexdigest()
assert render['qualification_sha256']==index['files']['qualification.json']['sha256']
assert render['figure_input_sha256']==index['files']['figure-input.json']['sha256']
storage=json.loads((report/'storage.json').read_text());assert not storage['linux']['present'] and storage['logical_bytes']<=16*1024*1024
print('Verified1 Lab CTest/OS;60 journeys/5 categories,24 source refusals,36 completions,5881 actual steps;12204 old lines exact;10 reviews;unchanged1424-byte owner;measured figure.')
