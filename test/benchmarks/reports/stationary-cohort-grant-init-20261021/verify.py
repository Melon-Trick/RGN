"""Verify deterministic ungranted C++ cohort ceilings and bounded retained evidence."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda data:hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];q=json.loads((base/'qualification.json').read_text())
 assert q['passed'] and q['parent'].startswith('35aa39d7')
 assert not any(q[k] for k in ['remaining_closed','large_ground_solved','public_collective_recovery_delivered'])
 assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(base/'evidence.zip') as z:
  read=lambda name:json.loads(z.read(name))
  assert set(z.namelist())==set(q['entries'])
  assert not any('docs/edgn/steering.txt' in name for name in z.namelist())
  for name,digest in q['entries'].items():assert sha(z.read(name))==digest,name
  for name,digest in q['source_files'].items():
   assert sha(z.read('frozen/'+name).replace(b'\r\n',b'\n'))==digest,name
   if args.current:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
  for name in ['README.md','verify.py']:assert z.read('report/'+name)==(base/name).read_bytes()
  red=read('red/regression.json');assert not red['passed']
  assert any(s['name']=='build' and not s['passed'] for s in red['stages'])
  assert b'uninitialized' in z.read('red/build.log') and b'ungrantedCohort' in z.read('red/build.log')
  assert b'maximumBodies, maximumOrders, maximumCertificateChecks;' in z.read('parent-header.h')
  for prefix,count in [('windows',13),('linux',13),('windows-short',4)]:
   r=read(prefix+'/regression.json');assert r['passed'] and r['tests']==count and all(s['passed'] for s in r['stages'])
   xml=ET.fromstring(z.read(prefix+'/tests.xml'));assert int(xml.get('tests'))==count
   assert all(int(xml.get(k,0))==0 for k in ['errors','failures','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(r['selected_tests'])
   assert 'rgn.stationary-cohort-owner' in r['selected_tests']
   if count==13:
    assert {'rgn.c-api-stationary-cohort','rgn.java-abi-layout','rgn.java-transport-boundaries','rgn.numeric-default-baseline'}<=set(r['selected_tests'])
    log=z.read(prefix+'/java.log');assert b'BUILD SUCCESSFUL' in log and b'RGN Java binding test suite passed' in log
  review=read('review/qualification.json');assert review['passed'] and all(s['exit']==0 for s in review['stages'])
  for name,digest in review['sources'].items():assert sha(z.read('frozen/'+name))==digest,name
  memory=read('memory/qualification.json');assert memory['passed'] and memory['exit']==0
  log=z.read('memory/memcheck.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
  if args.current:assert sha((root/'build/Linux/editor-headless/native/tests/rgn.stationary-cohort-owner').read_bytes())==memory['binary_sha256']
 print('Ungrant initialization evidence verified; collective Studio integration and Ground refusals remain open')
if __name__=='__main__':main()
