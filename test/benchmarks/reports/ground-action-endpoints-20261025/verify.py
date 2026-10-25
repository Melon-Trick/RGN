"""Verify the bounded action endpoint repair and retain broader parity limitations."""
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
import hashlib,json,re,sys
base=Path(__file__).resolve().parent;root=base.parents[3]
sha=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((base/'qualification.json').read_text(encoding='utf-8'))
assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
assert sha((base/'endpoints.png').read_bytes())==q['image_sha256']
prior=root/'test/benchmarks/reports/continuous-portal-endpoints-20261025/evidence.zip'
assert sha(prior.read_bytes())==q['prior_evidence_sha256']
with ZipFile(base/'evidence.zip') as z, ZipFile(prior) as old:
 manifest=json.loads(z.read('members.json'))
 assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  data=z.read(r['name']);assert len(data)==r['bytes'] and sha(data)==r['sha256'],r['name']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 load=lambda name:json.loads(z.read('runs/'+name))
 assert z.read('renderer.py')==(base/'render.py').read_bytes()
 for name,digests in q['sources'].items():
  assert sha(z.read('source-before/'+name))==digests['before']
  if digests.get('deleted'):
   assert 'source-after/'+name not in z.namelist()
   if '--check-source' in sys.argv:assert not (root/name).exists(),name
  else:
   assert sha(z.read('source-after/'+name))==digests['after']
   if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digests['normalized'],name
 for name,digest in q['unchanged'].items():
  assert sha(z.read('contracts/'+name).replace(b'\r\n',b'\n'))==digest
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest
 before=z.read('source-before/native/src/navigation/ground/ground_surface_rounding.cpp').decode().replace('\r\n','\n')
 after=z.read('source-after/native/src/navigation/ground/query/ground_query_mesh_geometry.cpp').decode().replace('\r\n','\n')
 calculation=before[before.index('bool roundSurfacePoint('):before.rindex('} // namespace rgn::ground::detail')]
 calculation=calculation.replace('bool roundSurfacePoint(','bool roundDetailedSurfacePoint(').replace('radius <= 4','radius <= maximumSurfaceRoundingUlps')
 moved=after[after.index('bool roundDetailedSurfacePoint('):after.index('void closestPointOnDetailEdges(')]
 normalize=lambda s:re.sub(r'\s+','',re.sub(r'//[^\n]*','',s))
 assert normalize(calculation)==normalize(moved)
 assert 'maximumSurfaceRoundingUlps = 4' in after
 assert load('calculation-equivalence.json')['equivalent']
 raw=z.read('runs/attachment-before.log');assert b'checked=2304 unsupported=512 premise_failures=0' in raw
 for name,path in q['feedback'].items():
  r=load(path);text=z.read('runs/'+path.rsplit('/',1)[0]+'/tests.log')
  if name=='red-windows':
   assert not r['passed'] and any(s['name']=='build' and s['passed'] for s in r['stages'])
   assert text.count(b'attached action endpoints must lie on their captured surface')==512
   assert b'both fixture endpoints must attach' not in text
  else:
   assert r['passed'] and all(s['passed'] for s in r['stages'])
   count=26 if name.startswith('after-') else 12 if name.startswith('ports-') else 3 if name.startswith('final-') else 1
   assert ('100% tests passed, 0 tests failed out of '+str(count)).encode() in text
   if name.startswith('ports-'):assert b'BUILD SUCCESSFUL' in z.read('runs/'+path.rsplit('/',1)[0]+'/java.log')
 objects=load('import-object-comparison.json');assert len(objects)==4 and all(r['identical'] and r['sha256']==r['final_sha256'] for r in objects)
 windows=load('corpus/windows/report/regression.json');assert windows['passed'] and len(windows['cases'])==3
 for c in windows['cases']:
  assert c['passed'] and c['timeout']==600
  assert re.findall(r'unsupported_points=([0-9]+)',c['stdout'])==['0','0']
 oldaudit=json.loads(old.read('runs/historical-linux/audit.json'))
 assert not oldaudit['passed'] and sum(int(r['unsupported_points']) for c in oldaudit['configurations'] for r in c['summaries'])==33
 historical=load('historical-linux/audit.json');observer=load('classification.json')
 assert historical['passed'] and len(historical['configurations'])==6 and observer['physical_batch_omitted']
 summaries=[]
 for h,c in zip(historical['configurations'],observer['configurations'],strict=True):
  assert h['passed'] and h['historical_contracts_passed'] and h['raw_retired'] and not h['timeout']
  assert h['summaries']==c['summaries'] and not c['classifications']
  assert h['command'][2:5]==['64',h['mode'],'42'] and h['command'][-1]=='--audit-support'
  assert sha((root/('test/fixtures/recast-v1.6.0/'+h['mesh']+'.obj')).read_bytes())==h['fixture_sha256']
  data=z.read('runs/historical-linux/'+c['name']+'.zip');assert sha(data)==h['archive_sha256']
  with ZipFile(BytesIO(data)) as nested:
   for r in json.loads(nested.read('members.json')):
    value=nested.read(r['name']);assert len(value)==r['bytes'] and sha(value)==r['sha256']
  summaries+=h['summaries']
 assert sum(int(r['queries']) for r in summaries)==1536 and sum(int(r['checked_points']) for r in summaries)==281073
 assert all(int(r[k])==0 for r in summaries for k in ('unsupported_points','unsupported_origins','lost_routes','malformed_routes','query_errors'))
 assert sum(int(r['extra_routes']) for r in summaries)==6 and sum(int(r['action_differences']) for r in summaries)==45
 for host in ('windows','linux'):
  assert load('motion-all-after/'+host+'/results.json')['summary']==dict(queries=20,admitted=20,gaps=0)
  assert z.read('runs/motion-all-after/'+host+'/capture.stdout')==old.read('runs/motion-all-after/'+host+'/capture.stdout')
 debug=load('debug-coherence.json');assert debug['passed'] and debug['physical_batch_omitted']
 assert sum(r['checks'] for r in debug['rows'])==60 and all(r['failures']==0 for r in debug['rows'])
 strict=load('strict/results.json');assert strict['passed'] and len(strict['rows'])==5 and all(r['exit_code']==0 for r in strict['rows'])
 memory=load('memory/report/regression.json');assert memory['passed'] and sum(r['allocations'] for r in memory['memory'])==677332
 for r in memory['memory']:
  assert r['allocations']==r['frees'];text=z.read('runs/memory/'+r['name']+'-memcheck.log')
  assert b'ERROR SUMMARY: 0 errors' in text and b'in use at exit: 0 bytes in 0 blocks' in text
 build=load('bench-build/regression.json');assert build['passed'] and len(build['links'])==20
 assert set(build['changed'])=={'ground-navigation','ground-streaming','ground-scenarios'}
 assert all(r['reference']==r['candidate'] for r in build['objects'].values())
 bench=load('bench-measure/regression.json');assert bench['passed'] and bench['failures']==[]
 contracts=[s for s in bench['stages'] if s['name'].startswith('contract-')];assert len(contracts)==21 and all(s['passed'] for s in contracts)
 for name,r in bench['benchmarks'].items():assert r['timing']['passed'] and all(len(s)==8 for s in r['samples'].values())
 timer=bench['benchmarks']['ground-streaming']['internal_timer'];assert timer['passed'] and timer['ceiling_ms']==320 and not timer['ceiling_violations']
 assert timer['distributions']['candidate']['max_ms']==184.053 and timer['distributions']['reference_control']['max_ms']==194.603
 allowed={(r['bytes'],r['sha256']) for r in manifest+q['omitted_compiled_products']+q['obsolete_rounding_objects']}
 assert q['retirement']['historical_raw_already_retired_bytes']==sum(c['raw_bytes'] for c in historical['configurations'])
retired=q['retirement'];data=(base/'retirement.zip').read_bytes()
assert len(data)==retired['archive_bytes'] and sha(data)==retired['archive_sha256']
with ZipFile(BytesIO(data)) as z:
 manifest=json.loads(z.read('members.json'))
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  value=z.read(r['name']);assert len(value)==r['bytes'] and sha(value)==r['sha256']
 for host,expected in retired['hosts'].items():
  receipt=json.loads(z.read(host+'.json'))
  assert receipt['host']==host and receipt['archive_sha256']==q['archive_sha256']
  assert expected['files']==receipt['files']==len(receipt['rows'])
  assert expected['bytes']==receipt['bytes']==sum(r['bytes'] for r in receipt['rows'])
  assert all((r['bytes'],r['sha256']) in allowed for r in receipt['rows'])
 assert sum(bool(r.get('obsolete_object')) for host in retired['hosts'] for r in json.loads(z.read(host+'.json'))['rows'])==2
print('Verified: shared repair, 2304 kernel checks, 1536 strict corpus comparisons, ports/memory and controlled benchmarks; broader parity remains open.')
