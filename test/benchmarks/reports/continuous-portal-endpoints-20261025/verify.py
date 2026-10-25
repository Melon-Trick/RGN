"""Verify portal attribution without converting action or timing refusals into passes."""
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
import hashlib,json,re,sys
base=Path(__file__).resolve().parent;root=base.parents[3]
sha=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((base/'qualification.json').read_text(encoding='utf-8'))
assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
assert sha((base/'support.png').read_bytes())==q['image_sha256']
assert sha((base/'retirement.zip').read_bytes())==q['retirement']['sha256']
prior=root/'test/benchmarks/reports/ground-funnel-anchors-20261025/evidence.zip'
assert sha(prior.read_bytes())==q['prior_evidence_sha256']
with ZipFile(base/'evidence.zip') as z, ZipFile(prior) as old:
 manifest=json.loads(z.read('members.json'))
 assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for row in manifest:
  data=z.read(row['name']);assert len(data)==row['bytes'] and sha(data)==row['sha256'],row['name']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 allowed={(r['bytes'],r['sha256']) for r in manifest}
 allowed.update((r['bytes'],r['sha256']) for r in q['omitted_compiled_products'])
 with ZipFile(base/'retirement.zip') as retired:
  for host,key in [('windows','windows_bytes'),('linux','linux_duplicates_bytes')]:
   receipt=json.loads(retired.read(host+'.json'))
   assert receipt['archive_sha256']==q['archive_sha256'] and receipt['files']==len(receipt['rows'])
   assert sum(r['bytes'] for r in receipt['rows'])==receipt['bytes']==q['retirement'][key]
   assert all((r['bytes'],r['sha256']) in allowed for r in receipt['rows'])
 load=lambda name:json.loads(z.read('runs/'+name))
 assert z.read('renderer.py')==(base/'render.py').read_bytes()
 for name,digests in q['sources'].items():
  for folder,key in [('source-before','before'),('source-after','after')]:assert sha(z.read(folder+'/'+name))==digests[key]
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digests['normalized'],name
 for name,digest in q['unchanged'].items():
  assert sha(z.read('contracts/'+name).replace(b'\r\n',b'\n'))==digest
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest
 for name,path in q['feedback'].items():
  r=load(path);text=z.read('runs/'+path.rsplit('/',1)[0]+'/tests.log')
  if name=='red-windows':
   assert not r['passed'] and any(s['name']=='build' and s['passed'] for s in r['stages'])
   assert text.count(b'continuous portals must compose native endpoints without unowned representatives')==8
  else:
   assert r['passed'] and all(s['passed'] for s in r['stages'])
   assert b'100% tests passed, 0 tests failed out of 10' in text
   if name.startswith('ports-'):assert b'BUILD SUCCESSFUL' in z.read('runs/'+path.rsplit('/',1)[0]+'/java.log')
 for host in ('windows','linux'):
  r=load('motion-all-after/'+host+'/results.json');assert r['summary']==dict(queries=20,admitted=20,gaps=0)
  assert z.read('runs/motion-all-after/'+host+'/capture.stdout')==old.read('runs/motion-all-after/'+host+'/capture.stdout')
 original=json.loads(old.read('runs/corpus/windows/report/regression.json'))
 comparison=load('windows-comparison.json');current=load('corpus/windows/report/regression.json')
 assert [r['passed'] for r in current['cases']]==[True,True,False]
 totals={}
 for role,report in [('before',original),('after',current)]:
  count=0
  for case in report['cases']:
   name=case['name'].split('.')[-1];assert case['timeout']==600
   text=case.get('stdout') or z.read('runs/corpus/windows/report/'+name+'.log').decode()
   rows=[dict(token.split('=',1) for token in line.split()) for line in text.splitlines() if line.startswith('mesh=')]
   assert rows==comparison[role][name]
   assert all(int(row[k])==0 for row in rows for k in ('lost_routes','malformed_routes','unsupported_origins','query_errors'))
   count+=sum(int(row['unsupported_points']) for row in rows)
  totals[role]=count
 assert totals==dict(before=269,after=2)
 historical=load('historical-linux/audit.json');observer=load('classification.json')
 assert sum(c['raw_bytes'] for c in historical['configurations'])==q['retirement']['linux_cases_bytes']
 assert load('results.json')['raw_bytes']==q['retirement']['linux_initial_witness_bytes']
 assert sum(q['retirement'][key] for key in ('windows_bytes','linux_duplicates_bytes','linux_cases_bytes','linux_initial_witness_bytes'))==q['retirement']['total_bytes']
 assert not historical['passed'] and len(historical['configurations'])==6
 assert observer['observer_only'] and observer['physical_batch_omitted']
 summaries=[];classified=[]
 for h,c in zip(historical['configurations'],observer['configurations'],strict=True):
  assert h['summaries']==c['summaries'] and h['historical_contracts_passed'] and h['raw_retired']
  assert h['command'][2:5]==['64',h['mode'],'42'] and h['command'][-1]=='--audit-support' and not h['timeout']
  assert sha((root/('test/fixtures/recast-v1.6.0/'+h['mesh']+'.obj')).read_bytes())==h['fixture_sha256']
  data=z.read('runs/historical-linux/'+c['name']+'.zip');assert sha(data)==h['archive_sha256']
  with ZipFile(BytesIO(data)) as nested:
   for member in json.loads(nested.read('members.json')):
    raw=nested.read(member['name']);assert len(raw)==member['bytes'] and sha(raw)==member['sha256']
  summaries+=h['summaries'];classified+=c['classifications']
 assert sum(int(r['queries']) for r in summaries)==1536
 assert sum(int(r['checked_points']) for r in summaries)==281158
 assert sum(int(r['unsupported_points']) for r in summaries)==len(classified)==33
 assert all(r['owned']=='1' for r in classified)
 assert sum(r['entry']=='1' for r in classified)==6 and sum(r['exit']=='1' for r in classified)==27
 assert sum(h['passed'] for h in historical['configurations'])==5
 diagnosis=load('landing-diagnosis.json');assert len(diagnosis)==2
 assert all(r['landing_actions'] and r['exact_xy_triangles']==0 for r in diagnosis)
 strict=load('strict/results.json');assert strict['passed'] and len(strict['rows'])==2
 memory=load('memory/report/regression.json');assert memory['passed']
 assert sum(r['allocations'] for r in memory['memory'])==3636
 for r in memory['memory']:
  assert r['allocations']==r['frees']
  text=z.read('runs/memory/'+r['name']+'-memcheck.log');assert b'ERROR SUMMARY: 0 errors' in text and b'in use at exit: 0 bytes in 0 blocks' in text
 build=load('bench-build/regression.json');initial=load('bench-build-initial-selection/regression.json')
 assert build['passed'] and any(s['name']=='build' and s['passed'] for s in initial['stages'])
 assert set(build['changed'])=={'navigation-engine','ground-streaming','multi-domain'} and len(build['links'])==20
 assert all(r['reference']==r['candidate'] for r in build['objects'].values())
 bench=load('bench-measure/regression.json');assert not bench['passed']
 contracts=[s for s in bench['stages'] if s['name'].startswith('contract-')];assert len(contracts)==21 and all(s['passed'] for s in contracts)
 assert bench['failures']==[dict(name='ground-streaming',kind='internal-timer',verdict='ceiling_exceeded')]
 for name,r in bench['benchmarks'].items():assert r['timing']['passed'] and all(len(s)==8 for s in r['samples'].values())
 timer=bench['benchmarks']['ground-streaming']['internal_timer'];assert not timer['passed'] and timer['ceiling_ms']==320
 assert [(r['role'],r['value_ms']) for r in timer['ceiling_violations']]==[('candidate',382.254),('reference_control',564.932)]
print('Verified: portal attribution, native/ports/memory and unchanged flat routes; 33 action refusals and timer ceiling remain open.')
