"""Verify retained public-owner evidence without claiming collective Ground recovery."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda data:hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];proof=json.loads((base/'qualification.json').read_text())
 assert proof['passed'] and proof['parent'].startswith('06ea17d8') and proof['public_owned_preparation_qualified']
 assert not any(proof[k] for k in ['remaining_closed','large_ground_solved','public_collective_recovery_delivered'])
 assert sha((base/'evidence.zip').read_bytes())==proof['archive_sha256']
 with zipfile.ZipFile(base/'evidence.zip') as z:
  read=lambda name:json.loads(z.read(name))
  assert set(z.namelist())==set(proof['entries'])
  assert not any('docs/edgn/steering.txt' in name for name in z.namelist())
  for name,digest in proof['entries'].items():assert sha(z.read(name))==digest,name
  for name,digest in proof['source_files'].items():
   assert sha(z.read('frozen/'+name).replace(b'\r\n',b'\n'))==digest,name
   if args.current:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
  for name in ['README.md','verify.py']:assert z.read('report/'+name)==(base/name).read_bytes(),name
  for name,digest in proof['protected_policy_files'].items():
   assert sha(z.read('policies/'+name))==digest
   if args.current:assert sha((root/name).read_bytes())==digest,name
  for prefix,count in [('validation/windows/qualified/',80),('validation/windows/final/',4),('validation/linux/qualified/',80)]:
   result=read(prefix+'regression.json');assert result['passed'] and result['tests']==count
   assert all(s['passed'] for s in result['stages'])
   xml=ET.fromstring(z.read(prefix+'tests.xml'));assert int(xml.get('tests'))==count
   assert all(int(xml.get(k,0))==0 for k in ['failures','errors','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(result['selected_tests'])
   if count==80:
    assert {'rgn.stationary-cohort-owner','rgn.c-api-stationary-cohort','rgn.ground-motion-corpus','rgn.editor-replan-corpus','rgn.cbs-reservations','rgn.mapf'}<=set(result['selected_tests'])
    log=z.read(prefix+'java.log');assert b'BUILD SUCCESSFUL' in log and b'RGN Java binding test suite passed' in log and b':verifyPublication' in log
  for prefix in ['real/windows/','real/linux/']:
   q=read(prefix+'qualification.json');assert q['passed'] and not q['native_object_substitution']
   a=read(prefix+'exact-host.json');b=read(prefix+'requested.json')
   assert a['status']==0 and a['source_status']==0 and len(a['rows'])==3
   assert a['total_physical_steps']==5293 and a['maximum_physical_steps']==8192 and a['certificate_checks']==70018
   assert a['candidate_ledger_after_release']==b['candidate_ledger_after_release']==0
   assert b['status']==1 and b['orders']==b['physical_steps']==0 and not b['rows'] and b['tracking_margin']>0
   for row in a['rows']:
    assert row['occupation'][0]['seconds']==a['begin_seconds'] and row['occupation'][-1]['seconds']==a['end_seconds']
   old=read(prefix+'private-exact-host.json') if prefix=='real/windows/' else read('reference-forecasts/exact-host.json')
   assert a['order']==old['order'] and a['physical_steps']==old['physical_steps']
   for current,previous in zip(a['rows'],old['rows']):
    for key in ['actor','steps','preparation_pair_checks','terminal','points']:assert current[key]==previous[key],(prefix,key)
  memory=read('memory/qualification.json');assert memory['passed'] and len(memory['binaries'])==3
  for name,digest in memory['binaries'].items():
   log=z.read('memory/'+name+'.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
   if args.current:assert sha((root/'build/Linux/editor-headless/native/tests'/name).read_bytes())==digest
  owners=read('review/owners/qualification.json');final=read('review/final-contracts/qualification.json')
  assert owners['passed'] and final['passed'] and all(s['exit']==0 for q in [owners,final] for s in q['stages'])
  sources={**owners['sources'],**final['sources']};assert len(sources)==5
  for name,digest in sources.items():assert sha(z.read('frozen/'+name))==digest,name
  bench=read('benchmarks/regression.json');assert bench['passed'] and len(bench['rows'])==21 and not bench['failures']
  assert all(s['passed'] for s in bench['stages'])
  for row in bench['rows']:
   if not row['identical']:
    timing=bench['benchmarks'][row['name']]['timing'];assert timing['passed'] and timing['verdict']=='passed' and timing['reference_control']['passed']
  history=read('historical/qualification.json');assert history['passed'] and len(history['rows'])==9
  assert all(row['non_cpu_facts_identical'] for row in history['rows'])
  profile=read('profile/qualification.json');assert profile['passed'] and profile['stdout_identical'] and profile['samples']>0
  assert not profile['lost_events'] and profile['unknown_percent']==0
  assert not read('failed/native-clearance/regression.json')['passed'] and not read('failed/real-clearance/qualification.json')['passed']
 print('Public owned cohort evidence verified; nine Ground refusals and full remaining goal remain open')
if __name__=='__main__':main()
