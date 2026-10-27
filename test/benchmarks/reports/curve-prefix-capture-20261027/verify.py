"""Retained prefix certificates and explicit adjacent refusals; no global qualification."""
import argparse,csv,hashlib,io,json,re,zipfile
from pathlib import Path
import xml.etree.ElementTree as ET

def sha(data):return hashlib.sha256(data).hexdigest()
def verify(check_source=False):
 report=Path(__file__).resolve().parent;q=json.loads((report/'qualification.json').read_text())
 assert sha((report/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(report/'evidence.zip') as z:
  manifest=json.loads(z.read('MANIFEST.json'));assert set(z.namelist())==set(manifest)|{'MANIFEST.json'}
  for name,record in manifest.items():
   data=z.read(name);assert len(data)==record['bytes'] and sha(data)==record['sha256'],name
  def raw(name):return z.read('scratch/'+name)
  def obj(name):return json.loads(raw(name))
  def one(folder,leaf):
   paths=[n for n in manifest if n.startswith('scratch/'+folder+'/') and n.endswith('/'+leaf)]
   assert len(paths)==1,paths
   return z.read(paths[0])
  for folder,total,failed in [('windows-consumers',12,1),('linux/development',15,1)]:
   record=json.loads(one(folder,'regression.json'));tests=ET.fromstring(one(folder,'tests.xml'))
   assert record['passed'] is False and len(record['selected_tests'])==total
   assert int(tests.attrib['tests'])==total and int(tests.attrib['failures'])==failed
   failures={c.attrib['name'] for c in tests.findall('testcase') if c.find('failure') is not None}
   assert failures=={'rgn.ground-corpus.undulating-links'}
   assert 'identity policy lost a reachable congestion sample' in ET.tostring(tests).decode()
  # Final fast feedback includes the additional exact-scale and interior-bulge fixtures.
  for folder in ['windows-final','linux-final/development']:
   record=json.loads(one(folder,'regression.json'));tests=ET.fromstring(one(folder,'tests.xml'))
   assert record['passed'] is True and len(record['selected_tests'])==3
   assert int(tests.attrib['tests'])==3 and int(tests.attrib['failures'])==0
  before=list(csv.DictReader(io.StringIO(raw('original-minimal.stdout').decode())))
  after=list(csv.DictReader(io.StringIO(raw('formal-minimal-run.stdout').decode())))
  assert len(before)==len(after)==12
  assert all(v['arrived']=='0' and v['frames']=='2048' and v['physical']=='1' for v in before)
  assert all(v['arrived']==v['curved']==v['physical']=='1' and v['refused']=='0' for v in after)
  assert {int(v['frames']) for v in after}=={72,73}
  linux_after=list(csv.DictReader(io.StringIO(raw('minimal-linux/run.stdout').decode())))
  assert linux_after==after
  red=obj('red-green-result.json')['runs']
  assert [v['exit_code'] for v in red]==[0,0,1]
  assert 'original 2048-step cap' in raw('red-green-before-permanent.stderr').decode()
  initial=obj('linux/result.json')['runs']
  assert [v['exit_code'] for v in initial]==[1,0,0,0,1,1]
  final=obj('linux-final/result.json')
  assert final['sdk_identical'] and final['sdk_before_sha256']==final['sdk_after_sha256']
  assert all(v['exit_code']==0 for v in final['runs'])
  for folder in ['windows-final','linux-final/development']:
   text=one(folder,'tests.xml').decode()
   assert 'fitted_fold_journeys=144 complete_at_rest=144' in text
   assert 'interior_bulge_refusal=1' in text
  expected={
   'rgn.ground-corpus.dungeon':(30,2,True),
   'rgn.ground-corpus.undulating-walk':(14,18,True),
   'rgn.ground-corpus.undulating-links':(6,4,False)}
  for platform in ['windows','linux']:
   text=raw(platform+'-consumers-complete.log').decode()
   blocks=re.split(r'(?m)^\d+/\d+ Testing: ',text)[1:]
   found={}
   for block in blocks:
    name=block.splitlines()[0].strip()
    if name in expected:
     assert 'This part of the test output was removed' not in block
     found[name]=(block.count('reservation_gate=accepted '),
                  block.count('reservation_gate=baseline_motion_refused'), 'Test Passed.' in block)
   assert found==expected,found
  assert obj('geometry-result.json')['runs'][-1]['exit_code']==1
  assert 'identity policy lost a reachable congestion sample without motion' in raw('geometry-geometry.stderr').decode()
  assert 'identity_status=4' in raw('geometry-geometry.stdout').decode()
  for platform in ['windows','linux']:
   change=obj(platform+'-objects.json');assert change['before_count']==428 and change['after_count']==429
   assert change['removed']==[] and len(change['added'])==1 and 'curve_prefix_capture.cpp' in change['added'][0]
   assert all('trajectory_tracking.cpp' in n or 'navigation_trajectory_sampling.cpp' in n for n in change['changed']),change
  memory=obj('memory-profile/result.json');assert all(v['exit_code']==0 for v in memory['runs'])
  assert 'ERROR SUMMARY: 0 errors' in raw('memory-profile/memcheck.stderr').decode()
  bench=obj('benchmark/regression.json');assert bench['passed'] is True
  assert set(bench['binary_controls'])=={'navigation-engine','avoidance','path-following'}
  assert bench['binary_controls']['path-following']['identical'] is True
  for name in ['navigation-engine','avoidance']:
   timing=bench['benchmarks'][name]['timing']
   assert timing['passed'] and timing['reference_control']['passed']
   assert all(timing['distributions'][role]['count']==8 for role in ['reference','candidate','reference_control'])
  assert all(v['reference_sha256']==v['candidate_sha256'] for v in bench['object_controls'].values())
  for name,digest in q['source_sha256'].items():
   assert sha(z.read('after/'+name).replace(b'\r\n',b'\n'))==digest
   if check_source:assert sha((report.parents[3]/name).read_bytes().replace(b'\r\n',b'\n'))==digest
 print('curve-prefix: targeted contracts verified; links query refusal retained; remaining stays open')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--check-source',action='store_true');verify(p.parse_args().check_source)
