from pathlib import Path
import hashlib,json,tarfile
report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());archive=report/index['archive']
assert archive.stat().st_size==index['bytes'] and hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={};saved={};seen=set()
for name,item in index['files'].items():members.setdefault(item['member'],[]).append((name,item))
with tarfile.open(archive,'r:xz') as stream:
 for member in stream:
  assert member.isfile() and member.name in members
  raw=stream.extractfile(member).read()
  for name,item in members[member.name]:
   assert len(raw)==item['bytes'] and hashlib.sha256(raw).hexdigest()==item['sha256'],name
   seen.add(name)
   if name in ['qualification.json','review-qualified.json','format.json','layout.json','render.json','scratch-high-water.json']:saved[name]=json.loads(raw)
assert seen==set(index['files'])
q=saved['qualification.json'];assert set(q)=={'windows','linux'}
for r in q.values():
 assert r['ctests']==8 and r['final_ctests']==1 and r['direct_regressions']==7
 assert r['categories']==5 and r['accepted']==6 and r['frames']==3245
 assert len(r['cases'])==30 and sum(c[2]=='0' for c in r['cases'])==6
 assert len(r['historical'])==8 and all(x['identical'] for x in r['historical']) and r['old_lines']==12224
 assert r['rebuilds']
reviews=saved['review-qualified.json'];formats=saved['format.json']
assert len(reviews)==22 and all(r['returncode']==0 for r in reviews)
assert len(formats)==11 and all(r['passed'] for r in formats)
for r in reviews:
 assert r['lf_sha256']==q['windows']['inputs'][r['source']]==q['linux']['inputs'][r['source']]
 assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
assert [r['bytes'] for r in saved['layout.json']]==[1776,1784]
render=saved['render.json'];assert render['returncode']==0
assert render['png_sha256']==hashlib.sha256((report/'completion.png').read_bytes()).hexdigest()
assert render['qualification_sha256']==index['files']['qualification.json']['sha256']
peak=saved['scratch-high-water.json'];assert peak['observed_pre_compaction_bytes']>peak['planned_bytes']
storage=json.loads((report/'storage.json').read_text());assert not storage['linux']['present']
assert storage['observed_peak_before_compaction_bytes']==peak['observed_pre_compaction_bytes']
print('Verified7 direct regressions/OS plus final Lab;30 journeys/5 categories,3245 physical frames,6 completions/OS;8 old outputs exact;22 reviews; measured figure.')
