"""Verify the persisted Studio grant scope; large Ground delivery remains open."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda b:hashlib.sha256(b).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];q=json.loads((base/'qualification.json').read_text())
 assert q['passed'] and not q['large_ground_solved'] and not q['automatic_recovery_delivered'] and not q['remaining_closed']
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
  for prefix,count in [('windows',20),('linux',20),('final',6)]:
   r=read(prefix+'/regression.json');assert r['passed'] and r['tests']==count and all(s['passed'] for s in r['stages'])
   xml=ET.fromstring(z.read(prefix+'/tests.xml'));assert int(xml.get('tests'))==count and all(int(xml.get(k,0))==0 for k in ['errors','failures','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(r['selected_tests'])
  assert b'cohort_ui_disabled=12 moving_refusals=2 real_clicks=2 repeat_refusals=2 arrivals=4' in z.read('final/tests.xml')
  assert b'codec_omissions=5 codec_malformed=10 configured_refusals=14' in z.read('final/tests.xml')
  red=read('codec-red/regression.json');assert not red['passed']
  cases=ET.fromstring(z.read('codec-red/tests.xml')).findall('testcase')
  assert {c.get('name') for c in cases if c.find('failure') is not None}=={'rgn.editor-cohort-publication'}
  assert b'explicit collective grant survives scene codec' in z.read('codec-red/tests.xml')
  r=read('review/qualification.json');assert r['passed'] and len(r['sources'])==11 and len(r['stages'])==33 and all(s['exit']==0 for s in r['stages'])
  for n,h in r['sources'].items():assert sha(z.read('frozen/'+n))==h,n
  assert b"function 'readArrivalPlacement' has cognitive complexity of 20" in z.read('review/cognitive-decode.log')
  parent=read('parent-inspector/qualification.json');assert parent['passed'] and parent['cognitive']==156
  memory=read('memory/qualification.json');assert memory['passed'] and not memory['runner_jolt_memory_qualified']
  log=z.read('memory/memcheck.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
  h=read('historical/qualification.json');assert h['passed'] and len(h['rows'])==9 and h['scene_migration']
  assert all(r['non_cpu_facts_identical'] for r in h['rows'])
  for name in ['forward','reverse','shuffle-19']:assert read('historical/'+name+'/differences.json')==[]
  old=read('legacy-reader/legacy-reader.json');assert old['passed'] and old['exit']==2 and old['source_schema']==10
  audit=read('retirement/audit.json');assert audit['passed'] and not audit['stale_references']
  real=read('real-ground/observations.json');assert real['observations_complete'] and not real['large_ground_solved']
  assert real['rows'][0]['arrivals']==0 and not real['rows'][0]['cohort']['published']
  for name in ['reactive','certified']:
   r=read('ui/'+name+'.json');assert r['scene']['editor_schema']==10 and sum(a['arrival_s'] is not None for a in r['agents'])==2 and r['cohort_preparation']['published']
 print('Persisted Studio grant evidence verified; automatic recovery and nine large Ground cases remain open')
if __name__=='__main__':main()
