"""Verify bounded departure-grid evidence; no global qualification."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda data:hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];q=json.loads((base/'qualification.json').read_text())
 assert q['passed'] and q['parent'].startswith('a04a4f47') and q['time_grid_variants']==18
 assert not q['remaining_closed'] and not q['large_ground_solved'] and not q['studio_transaction_delivered']
 assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(base/'evidence.zip') as z:
  read=lambda name:json.loads(z.read(name))
  assert set(z.namelist())==set(q['entries'])
  assert not any('docs/edgn/steering.txt' in name or name.endswith('diff.log') for name in z.namelist())
  for name,digest in q['entries'].items():assert sha(z.read(name))==digest,name
  for name,digest in q['source_files'].items():
   assert sha(z.read('frozen/'+name).replace(b'\r\n',b'\n'))==digest,name
   if args.current:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
  for name in ['README.md','verify.py']:assert z.read('report/'+name)==(base/name).read_bytes()
  red=read('red/regression.json');assert not red['passed']
  assert b'every departure respects dwell and the common physical step grid' in z.read('red/tests.log')
  cases=ET.fromstring(z.read('red/tests.xml')).findall('testcase')
  assert {c.get('name') for c in cases if c.find('failure') is not None}=={'rgn.stationary-serial-preparation'}
  for prefix in ['windows','linux']:
   r=read(prefix+'/regression.json');assert r['passed'] and r['tests']==13 and all(s['passed'] for s in r['stages'])
   xml=ET.fromstring(z.read(prefix+'/tests.xml'));assert int(xml.get('tests'))==13
   assert all(int(xml.get(k,0))==0 for k in ['errors','failures','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(r['selected_tests'])
   assert {'rgn.stationary-serial-preparation','rgn.c-api-stationary-cohort','rgn.java-abi-layout','rgn.numeric-default-baseline'}<=set(r['selected_tests'])
   log=z.read(prefix+'/java.log');assert b'BUILD SUCCESSFUL' in log and b'RGN Java binding test suite passed' in log
  review=read('review/qualification.json');assert review['passed'] and len(review['stages'])==6
  assert all(s['exit']==0 for s in review['stages'])
  for name,digest in review['sources'].items():assert sha(z.read('frozen/'+name))==digest,name
  memory=read('memory/qualification.json');assert memory['passed'] and memory['exit']==0
  log=z.read('memory/memcheck.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
  bench=read('benchmarks/regression.json');assert bench['passed'] and not bench['failures'] and len(bench['rows'])==21
  assert all(s['passed'] for s in bench['stages'])
  for row in bench['rows']:
   assert row['identical']==(row['linked']['reference']['sha256']==row['linked']['candidate']['sha256'])
   if not row['identical']:
    assert bench['benchmarks'][row['name']]['timing']['passed'],row['name']
 print('Departure-grid evidence verified; Studio transaction and nine Ground refusals remain open')
if __name__=='__main__':main()
