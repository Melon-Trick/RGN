"""Verify prepared Studio capture evidence; do not qualify collective Runner delivery."""
import argparse,hashlib,json,xml.etree.ElementTree as ET,zipfile
from pathlib import Path
sha=lambda data:hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--current',action='store_true');args=p.parse_args()
 base=Path(__file__).resolve().parent;root=base.parents[3];q=json.loads((base/'qualification.json').read_text())
 assert q['passed'] and q['parent'].startswith('5732abe2')
 assert not any(q[k] for k in ['remaining_closed','large_ground_solved','collective_studio_delivery'])
 assert sha((base/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(base/'evidence.zip') as z:
  read=lambda name:json.loads(z.read(name))
  assert set(z.namelist())==set(q['entries'])
  assert not any('docs/edgn/steering.txt' in n for n in z.namelist())
  for name,digest in q['entries'].items():assert sha(z.read(name))==digest,name
  for name,digest in q['source_files'].items():
   assert sha(z.read('frozen/'+name).replace(b'\r\n',b'\n'))==digest,name
   if args.current:assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
  for name in ['README.md','verify.py']:assert z.read('report/'+name)==(base/name).read_bytes()
  for prefix,count in [('windows',35),('linux',35),('windows-final',3),('linux-final',3)]:
   r=read(prefix+'/regression.json');assert r['passed'] and r['tests']==count and all(s['passed'] for s in r['stages'])
   xml=ET.fromstring(z.read(prefix+'/tests.xml'));assert int(xml.get('tests'))==count
   assert all(int(xml.get(k,0))==0 for k in ['errors','failures','skipped','disabled'])
   assert {c.get('name') for c in xml.findall('testcase')}==set(r['selected_tests'])
   assert 'rgn.editor-actor-continuation' in r['selected_tests']
   if count==35:
    assert {'rgn.editor-reserved-execution','rgn.editor-reservation-corpus','rgn.ground-motion-corpus','rgn.editor-boundaries-guard'}<=set(r['selected_tests'])
    log=z.read(prefix+'/java.log');assert b'BUILD SUCCESSFUL' in log and b'RGN Java binding test suite passed' in log
   else:assert b'actor_continuation_playbacks=24 prepared_refusal_axes=11' in z.read(prefix+'/tests.xml')
  review=read('review/qualification.json');assert review['passed'] and len(review['sources'])==2 and all(s['exit']==0 for s in review['stages'])
  for name,digest in review['sources'].items():assert sha(z.read('frozen/'+name))==digest,name
  old=read('failed/include-review/qualification.json');assert not old['passed']
  assert b'no header providing "std::span"' in z.read('failed/include-review/tidy-contracts.log')
  memory=read('memory/qualification.json');assert memory['passed'] and memory['exit']==0
  log=z.read('memory/memcheck.log');assert b'All heap blocks were freed' in log and b'ERROR SUMMARY: 0 errors' in log
  history=read('history/qualification.json');assert history['passed'] and history['stdout_identical'] and all(s['exit']==0 for s in history['stages'])
  assert z.read('history/reference.stdout')==z.read('history/candidate.stdout') and b'actor_continuation_playbacks=12' in z.read('history/candidate.stdout')
  visual=read('visual/qualification.json');assert visual['passed'] and visual['samples']==1032 and all(s['exit']==0 for s in visual['stages'])
  assert sha(z.read('visual/observations.csv'))==visual['observations_sha256']
  assert sha((base/'playback.png').read_bytes())==visual['image_sha256']==sha(z.read('visual/playback.png'))
  if args.current:
   assert sha((root/'build/Linux/editor-headless/tools/editor/rgn.editor-actor-continuation-tests').read_bytes())==memory['binary_sha256']
   assert sha((root/'build/Linux/editor-headless/tools/editor/librgn_editor_actor_continuation.a').read_bytes())==history['candidate_owner_sha256']
   assert sha((root/'build/Linux/editor-headless/native/librgn_native.a').read_bytes())==history['native_archive_sha256']
 print('Prepared Studio capture evidence verified; collective Runner delivery and nine Ground refusals remain open')
if __name__=='__main__':main()
