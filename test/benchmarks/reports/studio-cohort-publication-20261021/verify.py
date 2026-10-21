"""Verify the composed Studio cohort scope, retained refusals and retirement evidence."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda b:hashlib.sha256(b).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];q=json.loads((base/'qualification.json').read_text())
 assert q['passed'] and not q['remaining_closed'] and not q['large_ground_solved'] and not q['persisted_grant_delivered']
 assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(base/'evidence.zip') as z:
  read=lambda n:json.loads(z.read(n))
  assert set(z.namelist())==set(q['entries'])
  assert not any('steering.txt' in n or n.endswith('diff.log') for n in z.namelist())
  for n,h in q['entries'].items():assert sha(z.read(n))==h,n
  for n,h in q['source_files'].items():
   assert sha(z.read('frozen/'+n).replace(b'\r\n',b'\n'))==h,n
   if args.current:assert sha((root/n).read_bytes().replace(b'\r\n',b'\n'))==h,n
  for n in ['README.md','verify.py']:assert z.read('report/'+n)==(base/n).read_bytes()
  broad=read('windows-broad/regression.json');assert not broad['passed'] and len(broad['selected_tests'])==38
  cases=ET.fromstring(z.read('windows-broad/tests.xml')).findall('testcase')
  assert len(cases)==38 and {c.get('name') for c in cases if c.find('failure') is not None}=={'rgn.editor-boundaries'}
  for prefix,count in [('windows-current',5),('linux-broad',38)]:
   r=read(prefix+'/regression.json');assert r['passed'] and r['tests']==count and all(s['passed'] for s in r['stages'])
   xml=ET.fromstring(z.read(prefix+'/tests.xml'))
   assert int(xml.get('tests'))==count and all(int(xml.get(k,0))==0 for k in ['errors','failures','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(r['selected_tests'])
   assert b'runner_arrivals=4' in z.read(prefix+'/tests.xml')
  for prefix in ['receipt-red','mode-red']:
   r=read(prefix+'/regression.json');assert not r['passed']
   cases=ET.fromstring(z.read(prefix+'/tests.xml')).findall('testcase')
   assert {c.get('name') for c in cases if c.find('failure') is not None}=={'rgn.editor-cohort-publication'}
  review=read('review/qualification.json');assert review['passed'] and len(review['sources'])==14
  assert len(review['stages'])==42 and all(s['exit']==0 for s in review['stages'])
  for n,h in review['sources'].items():assert sha(z.read('frozen/'+n))==h,n
  memory=read('memory/qualification.json');assert memory['passed'] and memory['exit']==0
  log=z.read('memory/memcheck.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log and b'transaction_variants=12' in log
  assert not memory['runner_jolt_memory_qualified']
  failed=read('memory-jolt-unavailable/qualification.json');assert not failed['passed'] and failed['exit']==-4
  assert b'Unrecognised instruction' in z.read('memory-jolt-unavailable/memcheck.log')
  history=read('historical/qualification.json');assert history['passed'] and len(history['rows'])==9
  assert all(r['non_cpu_facts_identical'] for r in history['rows'])
  audit=read('retirement/retirement-audit.json');assert audit['passed'] and not audit['stale_references']
  assert audit['archive_composition_objects'].count('cohort_publication.cpp.obj')==1
  fmt=read('retirement/format-audit.json');assert fmt['passed'] and all(r['only_include_order_changed'] for r in fmt['changed'])
  pilot=read('real-ground/observations.json');assert pilot['observations_complete'] and not pilot['large_ground_solved']
  r=pilot['rows'][0];assert r['arrivals']==0 and not r['cohort']['published']
  visual=read('visual/cohort.json');assert visual['steps']==480 and sum(a['arrival_s'] is not None for a in visual['agents'])==2
 print('Studio cohort evidence verified; persisted grant, late recovery and nine large Ground cases remain open')
if __name__=='__main__':main()
