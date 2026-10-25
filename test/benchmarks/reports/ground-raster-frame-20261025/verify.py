from pathlib import Path
from zipfile import ZipFile
import hashlib,json,subprocess
base=Path(__file__).resolve().parent;root=base.parents[3];sha=lambda b:hashlib.sha256(b).hexdigest()
q=json.loads((base/'qualification.json').read_text());assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256'];assert sha((base/'frame.png').read_bytes())==q['image_sha256']
with ZipFile(base/'evidence.zip') as z:
 manifest=json.loads(z.read('members.json'));assert len(z.namelist())==len(set(z.namelist()))==len(manifest)+1
 assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  b=z.read(r['name']);assert len(b)==r['bytes'] and sha(b)==r['sha256']
 assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
 assert z.read('renderer.py')==(base/'render.py').read_bytes()
 for name,digest in q['sources'].items():
  assert sha(z.read('source/'+name).replace(b'\r\n',b'\n'))==digest
  reference=subprocess.check_output(['git','show',q['reference_commit']+':'+name],cwd=root);assert sha(reference.replace(b'\r\n',b'\n'))==digest
 load=lambda n:json.loads(z.read('runs/'+n))
 for name,count in (('sweep',289),('synthetic',108)):
  l,w=load(name+'.json'),load('windows-'+name+'.json');assert l['exit_code']==w['exit_code']==0 and len(l['rows'])==count and l['rows']==w['rows']
 real=[r for r in load('sweep.json')['rows'] if r['kind']=='query'];assert len(real)==288
 assert all(r['status']==r['dijkstra'] for r in real)
 for mode in (0,1,2):
  for request in (0,1):
   for reverse in (0,1):
    a=next(r for r in real if (r['phase'],r['partition'],r['request'],r['reverse'],r['x'],r['y'])==(0,mode,request,reverse,0,0))
    b=next(r for r in real if (r['phase'],r['partition'],r['request'],r['reverse'],r['x'],r['y'])==(0,mode,request,reverse,0,2))
    assert a['status']==2 and b['status']==0 and (a['width'],a['depth'])==(b['width'],b['depth'])==(248,330)
 assert {r['removed'] for r in real if r['phase']==1}=={55}
 synthetic=load('synthetic.json')['rows']
 for mode in (0,1,2):
  a=[r for r in synthetic if r['partition']==mode and 1.64<r['width']<1.66];assert [r['status'] for r in a]==[2,2,0,2]
  assert {(r['grid_width'],r['grid_depth']) for r in a[:3]}=={(87,60)}
 aligned=load('aligned.json');assert aligned['experimental_only'] and aligned['physical_batch_omitted']
 summaries=[s for c in aligned['rows'] for s in c['summaries']]
 assert len(summaries)==6 and all(c['exit_code']==0 for c in aligned['rows'])
 assert sum(int(s['queries']) for s in summaries)==768
 assert sum(int(s['extra_routes']) for s in summaries)==2 and sum(int(s['action_differences']) for s in summaries)==33
 assert all(int(s[k])==0 for s in summaries for k in ('lost_routes','malformed_routes','unsupported_origins','unsupported_points','query_errors'))
 allowed={(r['bytes'],r['sha256']) for r in manifest+q['compiled_products']+q['live_products']}
assert sha((base/'retirement.zip').read_bytes())==q['retirement']['archive_sha256']
with ZipFile(base/'retirement.zip') as z:
 manifest=json.loads(z.read('members.json'));assert set(z.namelist())=={'members.json'}|{r['name'] for r in manifest}
 for r in manifest:
  b=z.read(r['name']);assert len(b)==r['bytes'] and sha(b)==r['sha256']
 for host,expected in q['retirement']['hosts'].items():
  r=json.loads(z.read(host+'.json'));assert r['archive_sha256']==q['archive_sha256'] and r['host']==host
  assert expected['files']==r['files']==len(r['rows']) and expected['bytes']==r['bytes']==sum(a['bytes'] for a in r['rows'])
  assert all((a['bytes'],a['sha256']) in allowed for a in r['rows'])
print('Verified: raster phase cause, six-triangle class reduction, both OS/three partitions, experimental extras6->2/actions45->33; production integration and body qualification remain open.')
