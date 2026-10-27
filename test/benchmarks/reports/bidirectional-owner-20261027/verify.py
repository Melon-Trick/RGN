"""Validate a bounded architecture extraction, retaining its known query refusal."""
import argparse,hashlib,json,zipfile
from pathlib import Path
import xml.etree.ElementTree as ET

def sha(data):return hashlib.sha256(data).hexdigest()
def verify(check_source=False):
 r=Path(__file__).resolve().parent;q=json.loads((r/'qualification.json').read_text());assert sha((r/'evidence.zip').read_bytes())==q['archive_sha256']
 with zipfile.ZipFile(r/'evidence.zip') as z:
  manifest=json.loads(z.read('MANIFEST.json'));assert set(z.namelist())==set(manifest)|{'MANIFEST.json'}
  for name,v in manifest.items():
   b=z.read(name);assert len(b)==v['bytes'] and sha(b)==v['sha256'],name
  def raw(name):return z.read('scratch/'+name)
  def obj(name):return json.loads(raw(name))
  def one(folder,leaf):
   names=[n for n in manifest if n.startswith('scratch/'+folder+'/') and n.endswith('/'+leaf)];assert len(names)==1,names
   return z.read(names[0])
  for folder in ['arch-final-windows','arch-final-linux/development']:
   record=json.loads(one(folder,'regression.json'));tests=ET.fromstring(one(folder,'tests.xml'))
   assert record['passed'] and len(record['selected_tests'])==4
   assert int(tests.attrib['tests'])==4 and int(tests.attrib['failures'])==0
   text=ET.tostring(tests).decode();assert 'directed_cost_oracle_comparisons=576' in text and 'cases=2352 failures=0' in text
  final=obj('arch-final-linux/result.json');assert all(v['exit_code']==0 for v in final['runs'])
  assert final['before_comment_sdk_sha256']==final['after_comment_sdk_sha256']
  assert 'complexity of 128 (threshold 25)' in raw('arch-memory/original-cognitive.stdout').decode()
  assert raw('before-run.stdout')==raw('extracted-owner-run.stdout')==raw('arch-native-geometry.stdout')
  assert obj('arch-native-result.json')['runs'][-1]['exit_code']==1
  assert 'identity policy lost a reachable congestion sample without motion' in raw('arch-native-geometry.stderr').decode()
  for platform in ['windows','linux']:
   v=obj(platform+'-objects.json');assert v['before_count']==v['after_count']==429
   assert len(v['changed'])==1 and 'bidirectional_route_search.cpp' in v['changed'][0]
   assert not v['added'] and not v['removed']
  mem=obj('arch-memory/result.json')['runs'];assert mem[0]['exit_code']==1 and all(v['exit_code']==0 for v in mem[1:])
  text=raw('arch-memory/memcheck.stderr').decode();assert 'ERROR SUMMARY: 0 errors' in text and 'in use at exit: 0 bytes' in text
  for folder,names in [('arch-benchmark',{'multi-domain','ground-streaming','navigation-engine'}),('arch-hot',{'route-attempt'})]:
   b=obj(folder+'/regression.json');assert b['passed'] and set(b['benchmarks'])==names
   for name in names:
    t=b['benchmarks'][name]['timing'];assert t['passed'] and t['reference_control']['passed']
    assert all(t['distributions'][role]['count']==8 for role in ['reference','candidate','reference_control'])
  for name,digest in q['source_sha256'].items():
   assert sha(z.read('after/'+name).replace(b'\r\n',b'\n'))==digest
   if check_source:assert sha((r.parents[3]/name).read_bytes().replace(b'\r\n',b'\n'))==digest
 print('bidirectional-owner: targeted architecture evidence verified; original query refusal retained')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--check-source',action='store_true');verify(p.parse_args().check_source)
