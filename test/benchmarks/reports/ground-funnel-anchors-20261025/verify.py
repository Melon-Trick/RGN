"""Verify finite witnesses and preserve every non-passing historical/timing verdict."""
from pathlib import Path
from zipfile import ZipFile
import hashlib,json,re,sys,xml.etree.ElementTree as ET

base=Path(__file__).resolve().parent;root=base.parents[3]
sha=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((base/'qualification.json').read_text(encoding='utf-8'))
assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
assert sha((base/'anchors.png').read_bytes())==q['image_sha256']
legacy=root/'test/benchmarks/reports/port-navigation-20260915/regression.zip'
assert sha(legacy.read_bytes())==q['historical_archive_sha256']
assert sha((base/'retirement.zip').read_bytes())==q['retirement']['sha256']
with ZipFile(base/'evidence.zip') as z:
 manifest=json.loads(z.read('members.json'))
 assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for row in manifest:
  data=z.read(row['name']);assert len(data)==row['bytes'] and sha(data)==row['sha256'],row['name']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 allowed={(r['bytes'],r['sha256']) for r in manifest}
 allowed.update((r['bytes'],r['sha256']) for r in q['omitted_compiled_products'])
 with ZipFile(base/'retirement.zip') as retired:
  for host in ('windows','linux'):
   receipt=json.loads(retired.read(host+'.json'))
   assert receipt['archive_sha256']==q['archive_sha256']
   assert receipt['files']==len(receipt['rows'])
   assert receipt['bytes']==sum(r['bytes'] for r in receipt['rows'])==q['retirement'][host+'_bytes']
   assert all((r['bytes'],r['sha256']) in allowed for r in receipt['rows'])
 load=lambda name:json.loads(z.read('runs/'+name))
 for name,digests in q['sources'].items():
  for folder,key in (('source-before','before'),('source-after','after')):
   assert sha(z.read(folder+'/'+name))==digests[key]
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digests['normalized'],name
 assert z.read('contracts/tools/visualization/render_ground_funnel_anchors.py')==(base/'render.py').read_bytes()
 old=z.read('original-benchmark.cpp').decode().replace('beyond_the_stars','rgn').replace('\r\n','\n')
 current=z.read('contracts/native/benchmarks/ground_streaming_benchmark.cpp').decode().replace('\r\n','\n')
 assert old==current
 for name,path in q['feedback'].items():
  result=load(path)
  if name=='red-windows':
   assert not result['passed'] and any(r['name']=='build' and r['passed'] for r in result['stages'])
   text=z.read('runs/'+path.rsplit('/',1)[0]+'/tests.log')
   assert text.count(b'Ground sampling must retain')==48
   assert b'fixture must build' not in text
   continue
  expected=24 if name.startswith('after-') else 13
  assert result['passed'] and result['tests']==expected
  cases=ET.fromstring(z.read('runs/'+path.rsplit('/',1)[0]+'/tests.xml')).findall('.//testcase')
  assert len(cases)==expected and not any(c.find(t) is not None for c in cases for t in ('failure','error','skipped'))
  if name.startswith('ports-'):
   assert result['publication'] and any(s['name']=='java' and s['passed'] for s in result['stages'])
   assert b'Ground straight capacity FFM: 36 exact routes, 24 genuine refusals' in z.read('runs/'+path.rsplit('/',1)[0]+'/java.log')
 for host in ('windows','linux'):
  before=load('motion-all-before/'+host+'/results.json');after=load('motion-all-after/'+host+'/results.json')
  assert before['summary']==dict(queries=20,admitted=18,gaps=2)
  assert after['summary']==dict(queries=20,admitted=20,gaps=0)
  assert before['source_sha256']==after['source_sha256']
  assert all(r['constraint']==1 and r['admitted']==1 for r in after['observations'])
  assert z.read('runs/motion-all-before/'+host+'/capture.stdout')==z.read('runs/'+host+'/capture.txt')
  assert z.read('runs/reference-'+host+'/capture.txt')==z.read('runs/'+host+'/capture.txt')
  assert load('reference-'+host+'/results.json')['routes_identical']
  old=load('audit.json')['hosts'][host]['summary'];assert old['failed_points']==0 and old['failed_segments']==4 and old['uncovered_connectors']==0
  audited=load('after-audit.json')['hosts'][host]
  assert audited['summary']==dict(points=9416,segments=9396,failed_points=0,failed_segments=0)
  assert sha(z.read('runs/motion-all-after/'+host+'/capture.stdout'))==audited['capture_sha256']
  corpus=load('corpus/'+host+'/report/regression.json');assert corpus['passed'] and len(corpus['cases'])==3
  for row in corpus['cases']:
   assert row['passed'] and row['timeout']==600
   assert row['command'][2:5]==(['64','walk','42'] if row['name'].endswith('dungeon') else ['14','links' if row['name'].endswith('links') else 'walk','42'])
   for key in ('lost_routes','malformed_routes','unsupported_origins','query_errors'):
    values=re.findall(key+r'=([0-9]+)',row['stdout']);assert len(values)==2 and set(values)=={'0'}
 controls=load('oracle-controls.json');assert controls['passed'] and controls['configurations']==16 and controls['assertions']==64
 analysis=load('analysis.json');assert analysis['summary']==dict(changed=59,old_outside=0,new_outside=0)
 assert set(analysis['changed_categories'])=={'points','corridor'}
 strict=load('strict/results.json');assert strict['passed'] and len(strict['rows'])==3 and all(r['exit_code']==0 for r in strict['rows'])
 memory=load('memory/report/regression.json');assert memory['passed'] and sum(r['allocations'] for r in memory['memory'])==2779343
 for row in memory['memory']:
  assert row['allocations']==row['frees']
  text=z.read('runs/memory/'+row['name']+'-memcheck.log')
  assert b'ERROR SUMMARY: 0 errors' in text and b'in use at exit: 0 bytes in 0 blocks' in text
 build=load('bench-build/regression.json');assert build['passed'] and len(build['links'])==20
 assert set(build['changed'])=={'ground-navigation','ground-streaming','ground-scenarios'}
 assert all(r['reference']==r['candidate'] for r in build['objects'].values())
 bench=load('bench-measure/regression.json');assert not bench['passed']
 contracts=[s for s in bench['stages'] if s['name'].startswith('contract-')]
 assert len(contracts)==21 and all(s['passed'] for s in contracts)
 assert bench['failures']==[dict(name='ground-streaming',kind='strict-comparison',error='Functional metric changed: path_points 1140 -> 1142')]
 for name in ('ground-navigation','ground-scenarios'):
  entry=bench['benchmarks'][name];assert entry['timing']['passed'] and all(len(r)==8 for r in entry['samples'].values())
 supplemental=load('streaming-transition/regression.json');assert not supplemental['passed'] and not supplemental['strict_gate_passed']
 entry=supplemental['entry'];assert entry['timing']['passed'] and entry['internal_timer']['verdict']=='ceiling_exceeded'
 assert all(len(rows)==8 for rows in entry['samples'].values())
 violations=entry['internal_timer']['ceiling_violations'];assert len(violations)==1 and violations[0]['role']=='reference_control'
 assert max(float(r['query_total_ms']) for r in entry['samples']['candidate'])==257.817
 assert float(violations[0]['value_ms'])==424.121 and entry['internal_timer']['ceiling_ms']==320
 assert supplemental['functional_transition_checked']
 assert supplemental['transition']==dict(reference=dict(path_points='1140',query_checksum='38496'),candidate=dict(path_points='1142',query_checksum='38560'))
print('Verified: functional anchors/admission/ports/Recast/memory; strict delta and reference timing refusal remain non-passing.')
