from pathlib import Path
from zipfile import ZipFile
import hashlib,json,sys,re
base=Path(__file__).resolve().parent;root=base.parents[3];sha=lambda b:hashlib.sha256(b).hexdigest()
q=json.loads((base/'qualification.json').read_text());assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256'];assert sha((base/'intent.png').read_bytes())==q['image_sha256']
with ZipFile(base/'evidence.zip') as z:
 manifest=json.loads(z.read('members.json'));assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  b=z.read(r['name']);assert len(b)==r['bytes'] and sha(b)==r['sha256'],r['name']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 assert z.read('renderer.py')==(base/'render.py').read_bytes()
 for name,digests in q['sources'].items():
  assert sha(z.read('source-before/'+name))==digests['before'] and sha(z.read('source-after/'+name))==digests['after']
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digests['normalized'],name
 for name,digest in q['unchanged'].items():
  assert sha(z.read('contracts/'+name).replace(b'\r\n',b'\n'))==digest
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest
 load=lambda name:json.loads(z.read('runs/'+name))
 for name,path in q['feedback'].items():
  r=load(path);directory='runs/'+path.rsplit('/',1)[0]+'/';tests=z.read(directory+'tests.log')
  if name=='red-windows':
   assert not r['passed'] and next(s for s in r['stages'] if s['name']=='build')['passed']
   assert tests.count(b'stream geometry callbacks must not change captured intent')==72
   assert tests.count(b'stream publication must retain its captured route and mesh')==72
   assert b'stream intent baseline must be available' not in tests
  else:
   count=24 if name.startswith('after-') else 9 if name.startswith('ports-') else 1
   assert ('100% tests passed, 0 tests failed out of '+str(count)).encode() in tests
   if name=='ports-windows':
    assert not r['passed'] and next(s for s in r['stages'] if s['name']=='tests')['passed']
    assert b'gradle-9.7.1-bin.zip.lck' in z.read(directory+'java.log')
    assert load('java-windows/regression.json')['passed'] and b'BUILD SUCCESSFUL' in z.read('runs/java-windows/java.log')
   else:assert r['passed'] and all(s['passed'] for s in r['stages'])
   if name=='ports-linux':assert b'BUILD SUCCESSFUL' in z.read(directory+'java.log')
   if name.startswith('final-'):
    junit=z.read(directory+'tests.xml');assert b'stream_intent_cases=72' in junit and b'stream_grant_cases=24' in junit
 old=load('grant-old.json');assert old['exit_code']==1 and old['callback_failures']==72 and old['route_failures']==72 and old['grant_failures']==24 and old['baseline_failures']==0
 assert load('strict/results.json')['passed'] and len(load('strict/results.json')['rows'])==2 and load('strict-final/results.json')['passed']
 corpus=load('classification.json');assert corpus['physical_batch_omitted'] and len(corpus['configurations'])==6
 prior=root/'test/benchmarks/reports/ground-action-endpoints-20261025/evidence.zip';assert sha(prior.read_bytes())==q['prior_corpus_sha256']
 with ZipFile(prior) as previous:reference=json.loads(previous.read('runs/classification.json'))
 assert all(a['summaries']==b['summaries'] for a,b in zip(corpus['configurations'],reference['configurations'],strict=True))
 summaries=[s for c in corpus['configurations'] for s in c['summaries']]
 assert sum(int(s['queries']) for s in summaries)==1536 and sum(int(s['checked_points']) for s in summaries)==281073
 assert all(not c['classifications'] and c['exit_code']==0 for c in corpus['configurations'])
 allocation_total=0;byte_total=0
 for directory,target,expected in (('memory-configuration-final','ground-build-configuration',154175),('memory-final','ground-build-ownership',695),('memory-publication','ground-publication-failure',285361)):
  r=load(directory+'/report/regression.json');stage=next(s for s in r['stages'] if s['name']==target)
  assert stage['passed']
  log=z.read('runs/'+directory+'/'+target+'-memcheck.log');assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
  counts=re.search(rb'total heap usage: ([\d,]+) allocs, ([\d,]+) frees, ([\d,]+) bytes allocated',log);assert counts
  allocations,frees,bytes_=(int(v.replace(b',',b'')) for v in counts.groups());assert allocations==frees==expected
  if target!='ground-build-configuration':assert '--soname-synonyms=somalloc=nouserintercepts' in stage['command']
  assert not any('--show-mismatched-frees=no' in arg for arg in stage['command'])
  allocation_total+=expected;byte_total+=bytes_
 assert allocation_total==440231 and byte_total==559814175
 build=load('bench-build/regression.json');measure=load('bench-measure/regression.json')
 assert build['passed'] and build['changed']==['ground-streaming'] and len(build['links'])==20
 assert all(v['reference']==v['candidate'] for v in build['objects'].values())
 assert old['library_sha256']==build['candidate_archive_sha256']
 assert measure['passed'] and not measure['failures'] and len([s for s in measure['stages'] if s['name'].startswith('contract-')])==21
 entry=measure['benchmarks']['ground-streaming'];assert entry['timing']['passed'] and all(len(v)==8 for v in entry['samples'].values())
 timer=entry['internal_timer'];assert timer['passed'] and timer['ceiling_ms']==320 and not timer['ceiling_violations']
 assert timer['distributions']['candidate']['max_ms']==213.995
 allowed={(r['bytes'],r['sha256']) for r in manifest+q['compiled_products']+[r for r in q['live_products']['files'] if r['compiled']]}
assert sha((base/'retirement.zip').read_bytes())==q['retirement']['archive_sha256']
with ZipFile(base/'retirement.zip') as z:
 manifest=json.loads(z.read('members.json'));assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  b=z.read(r['name']);assert len(b)==r['bytes'] and sha(b)==r['sha256']
 for host,expected in q['retirement']['hosts'].items():
  r=json.loads(z.read(host+'.json'));assert r['archive_sha256']==q['archive_sha256'] and r['host']==host
  assert expected['files']==r['files']==len(r['rows']) and expected['bytes']==r['bytes']==sum(a['bytes'] for a in r['rows'])
  assert all((a['bytes'],a['sha256']) in allowed for a in r['rows'])
print('Verified: 72 frozen-policy and24grant cases perOS,24Ground/9ports,1536 external comparisons unchanged,440231 clean allocations,21 benchmark gates; global raster/body/clock scope remains open.')
