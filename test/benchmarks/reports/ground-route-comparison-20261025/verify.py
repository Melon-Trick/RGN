"""Verify native evidence and re-evaluate the finite XY comparison without rebuilding SDKs."""
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
import hashlib,json,sys,runpy
sys.dont_write_bytecode=True
from chord_support import xy,gaps,binary32

base=Path(__file__).resolve().parent;root=base.parents[3]
sha=lambda b:hashlib.sha256(b).hexdigest()
q=json.loads((base/'qualification.json').read_text())
assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
assert sha((base/'routes.png').read_bytes())==q['image_sha256']
prior=root/'test/benchmarks/reports/ground-action-endpoints-20261025/evidence.zip'
assert sha(prior.read_bytes())==q['prior_evidence_sha256']
for name,digest in q['helpers'].items():assert sha((base/name).read_bytes().replace(b'\r\n',b'\n'))==digest
runpy.run_path(str(base/'oracle_tests.py'))
with ZipFile(base/'evidence.zip') as z,ZipFile(prior) as old:
 manifest=json.loads(z.read('members.json'));assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  data=z.read(r['name']);assert len(data)==r['bytes'] and sha(data)==r['sha256'],r['name']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 assert z.read('renderer.py')==(base/'render.py').read_bytes()
 for name,digest in q['source'].items():
  assert sha(z.read('source/'+name).replace(b'\r\n',b'\n'))==digest
  if '--check-source' in sys.argv:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
 load=lambda name:json.loads(z.read('runs/'+name))
 summary=load('summary.json');assert summary['reference_commit']==q['reference_commit'] and not summary['production_changes']
 historical={c['mesh']+'-'+c['mode']:c for c in json.loads(old.read('runs/historical-linux/audit.json'))['configurations']}
 assert sum(int(s['queries']) for c in historical.values() for s in c['summaries'])==1536
 observers={'linux':load('observer.json'),'windows':load('windows-observer.json')}
 fields=('queries','reference_success','lost_routes','extra_routes','action_differences','malformed_routes','unsupported_origins','unsupported_points','query_errors')
 for host,observer in observers.items():
  assert observer['passed'] and observer['physical_batch_omitted'] and len(observer['rows'])==3
  assert sum(int(s['queries']) for c in observer['rows'] for s in c['summaries'])==768
  audits=[a for c in observer['rows'] for a in c['audits']];assert len(audits)==51
  assert sum(a['reference_status']!=0 for a in audits)==6
  assert sum(len(a[k]['actions']) for a in audits for k in ('reference','streamed'))==68
  for c in observer['rows']:
   assert c['exit_code']==0 and c['command'][2:5]==['64',c['name'].rsplit('-',1)[-1],'42']
   for s,h in zip(c['summaries'],historical[c['name']]['summaries'],strict=True):assert all(s[k]==h[k] for k in fields)
  for a in audits:
   assert a['stream_status']==0
   for key in ('reference','streamed'):
    assert a[key]['unsupported_points']==0
    assert all(v['attached_debug_matches']>0 for v in a[key]['actions'])
    if a['reference_status']==0:assert a[key]['selected_actions_match']==1
  prefix='runs/windows-live/' if host=='windows' else 'runs/runs/'
  paths=[n for n in z.namelist() if n.startswith(prefix) and '-query' in n and n.endswith('.json')]
  assert len(paths)==51
  chords=0;excluded=0;routes=0
  for name in paths:
   capture=json.loads(z.read(name),parse_float=binary32)
   for key in ('reference','streamed'):
    path=capture[key]
    if not path['points']:continue
    routes+=1;triangles=[]
    for cell in path['corridor']:
     for t in cell['triangles']:
      box=[min(v[0] for v in t),min(v[1] for v in t),max(v[0] for v in t),max(v[1] for v in t)]
      triangles.append((box,[xy(v) for v in t]))
    for index,(a,b) in enumerate(zip(path['points'],path['points'][1:])):
     if any(action['entry']<=index<action['exit'] for action in path['actions']):excluded+=1;continue
     chords+=1;assert not gaps(a,b,triangles),(name,key,index)
  expected=summary['geometry'][host]
  assert routes==expected['captured_successful_routes']==96 and excluded==expected['excluded_action_segments']==68
  assert chords==expected['xy_chords']==(16772 if host=='linux' else 16774)
 graph=load('graph.json');assert graph['exit_code']==0 and len(graph['audits'])==6
 assert all(a['dijkstra_status']==2 and a['graph_status']==0 and not a['graph_reachable'] for a in graph['audits'])
 assert sorted(a['cross_endpoint_status'] for a in graph['audits'])==[0,0,2,2,2,2]
 assert len(summary['cross_os_metric_differences'])==2 and all(r['same_endpoints'] and abs(r['length_delta']-.0066833)<1e-12 for r in summary['cross_os_metric_differences'])
 assert load('oracle-tests.json')['checks']==113 and load('oracle-tests.json')['passed']
 allowed={(r['bytes'],r['sha256']) for r in manifest+q['compiled_products']+q['live_compiled_products']}
retired=q['retirement'];data=(base/'retirement.zip').read_bytes()
assert sha(data)==retired['archive_sha256'] and len(data)==retired['archive_bytes']
with ZipFile(BytesIO(data)) as z:
 manifest=json.loads(z.read('members.json'))
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  value=z.read(r['name']);assert len(value)==r['bytes'] and sha(value)==r['sha256']
 for host,expected in retired['hosts'].items():
  receipt=json.loads(z.read(host+'.json'));assert receipt['archive_sha256']==q['archive_sha256']
  assert receipt['host']==host and expected['files']==receipt['files']==len(receipt['rows'])
  assert expected['bytes']==receipt['bytes']==sum(r['bytes'] for r in receipt['rows'])
  assert all((r['bytes'],r['sha256']) in allowed for r in receipt['rows'])
print('Verified: 51 captured differences per OS, 68 attached actions per OS, 33546 covered XY chords, independent graph/projection classification; body/physics and cross-OS metric parity remain open.')
