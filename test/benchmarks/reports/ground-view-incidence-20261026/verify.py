from pathlib import Path
import argparse,hashlib,json,zipfile
p=argparse.ArgumentParser();p.add_argument('--check-source',action='store_true');p.add_argument('--check-references',action='store_true');p.add_argument('--check-profile',action='store_true');p.add_argument('--pre-cleanup',action='store_true');a=p.parse_args()
base=Path(__file__).resolve().parent;root=base.parents[3]
def digest(stream):
 h=hashlib.sha256();n=0
 while b:=stream.read(1024*1024):h.update(b);n+=len(b)
 return n,h.hexdigest()
def checkzip(path):
 with zipfile.ZipFile(path) as z:
  records=json.loads(z.read('members.json'));assert set(z.namelist())==set(records)|{'members.json'}
  for name,row in records.items():
   with z.open(name) as stream:assert digest(stream)==(row['bytes'],row['sha256']),name
 return records
def local(path):return Path('C:/'+path[len('/mnt/c/'):]) if root.drive and path.startswith('/mnt/c/') else Path(path)
q=json.loads((base/'qualification.json').read_text(encoding='utf-8'));records=checkzip(base/'evidence.zip')
with zipfile.ZipFile(base/'evidence.zip') as z:
 assert json.loads(z.read('manifest-input.json'))==q
 before=z.read('query-equivalence/before.bin');after=z.read('query-equivalence/after.bin');assert before==after and len(before)==q['query_equivalence']['fields']*4
 assert z.read('guard-probe/2.stderr').count(b'valid overlapping views must never hide a malformed selected input')==144
 assert b'independent_view_incidence_variants=144' in z.read('memory/report/ground-trajectory.log')
 for name in ('ground-trajectory','steering-visibility','motion-route'):
  text=z.read('memory/'+name+'-memcheck.log');assert b'ERROR SUMMARY: 0 errors' in text and b'in use at exit: 0 bytes in 0 blocks' in text
assert q['native_variants']==144 and q['query_equivalence']['fields']==221184
for host in ('windows','linux'):
 assert q['feedback'][host]['passed'] and len(q['feedback'][host]['selected_tests'])==29 and q['feedback'][host]['publication']
 assert q['actions'][host]['arrived']==41 and q['actions'][host]['acknowledged']==52 and len(q['actions'][host]['remaining_refusals'])==2
 assert q['journeys'][host]==dict(total=64,arrived=30,oversized_refusal=16,observation_refusal=18,iteration_limit=0,projected_compatible_arrivals=24)
 assert q['corpus'][host]['queries']==1536 and q['corpus'][host]['lost_routes']==q['corpus'][host]['unsupported_points']==q['corpus'][host]['query_errors']==0
assert q['strict']['passed'] and q['benchmarks']['passed'] and q['benchmarks']['absolute_guards']==21
assert q['benchmarks']['timing']['trajectory']['passed'] and q['benchmarks']['timing']['avoidance']['passed']
assert not q['benchmarks']['timing']['navigation-engine']['passed']  # retained original inconclusive, never relabelled
assert q['benchmarks']['navigation_confirmation']['passed'] and len(q['benchmarks']['navigation_confirmation']['rows'])==2
assert all(row['passed'] for row in q['benchmarks']['navigation_confirmation']['rows'])
assert q['profile']['samples']==12941 and q['profile']['lost_samples']==0
assert all(row['allocations']==row['frees'] for row in q['memory'])
if a.check_source:
 for name,expected in q['sources'].items():assert hashlib.sha256((root/name).read_bytes().replace(b'\r\n',b'\n')).hexdigest()==expected,name
if a.check_references:
 for name,row in q['benchmarks']['retained_candidates'].items():
  with local(row['path']).open('rb') as f:assert digest(f)[1]==row['sha256'],name
raw=json.loads((base/'raw-profiles.json').read_text(encoding='utf-8'))
if a.check_profile:
 path=root/raw['path']
 with path.open('rb') as f:assert digest(f)==(raw['bytes'],raw['sha256'])
 checkzip(path)
if a.pre_cleanup:
 print('Archive,results and requested inputs verified; cleanup pending.');raise SystemExit(0)
c=json.loads((base/'cleanup.json').read_text(encoding='utf-8'));assert c['confirmed_removed']
for name,expected in c['visuals'].items():
 data=(base/name).read_bytes();data=data.replace(b'\r\n',b'\n') if name.endswith('.svg') else data;assert hashlib.sha256(data).hexdigest()==expected,name
print(f'Verified{len(records)}members; selected Ground audit qualified,41/43 action journeys per OS; remaining123/222 recorded,goal open.')
