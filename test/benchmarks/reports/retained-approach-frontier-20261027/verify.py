"""Verify retained component evidence without compiling or rerunning navigation."""
from pathlib import Path
from io import BytesIO
import argparse,hashlib,json,math,struct,zipfile
import xml.etree.ElementTree as ET
parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
f=Path(__file__).resolve().parent;root=f.parents[3];q=json.loads((f/'qualification.json').read_text());archive=f/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 manifest=json.loads(z.read('MANIFEST.json'))
 assert len(manifest)==q['retention']['file_count']
 assert sum(e['bytes'] for e in manifest)==q['retention']['logical_bytes']
 for e in manifest:
  b=z.read(e['path']);assert len(b)==e['bytes'] and hashlib.sha256(b).hexdigest()==e['sha256']
 for path in q['reports'].values():
  d=json.loads(z.read(path));assert d['passed'] and len(d['selected_tests'])==4
  rows=ET.fromstring(z.read(path.replace('regression.json','tests.xml'))).findall('.//testcase')
  assert {e.attrib['name'] for e in rows}=={'rgn.path-following','rgn.movement-controller','rgn.controller-frontier','rgn.controller-lookahead'}
  assert all(all(e.find(tag) is None for tag in ['failure','error','skipped']) for e in rows)
  text=''.join(''.join(e.itertext()) for e in rows)
  assert all(s in text for s in ['retained_frontier_variants=96','ground_frontier_arrivals=18 braking_prefix_holds=6','anchored_approach_journeys=576','physical_lookahead_journeys=96'])
 for host in ['windows','linux']:
  d=json.loads(z.read('recast-'+host+'/result.json'));assert d['passed'] and len(d['journeys'])==4
  assert [r['steps'] for r in d['journeys']]==[832,5082,832,5082]
  assert all(r['state']==5 and r['acknowledged']==r['executions'] for r in d['journeys'])
 def stream(phase):
  prefix=phase+'-linux';d=json.loads(z.read(prefix+'/result.json'))
  with zipfile.ZipFile(BytesIO(z.read(prefix+'/commands.zip'))) as inner:b=inner.read('commands.bin')
  assert hashlib.sha256(b).hexdigest()==d['command_sha256']
  rows=z.read(prefix+'/journeys.log').decode().splitlines();assert len(rows)==64 and all('terminal=1' in row for row in rows)
  return b
 a,b=stream('before'),stream('after');assert a[8:]==b[8:] and len(b)==1366896
 assert struct.unpack('<II',a[:8])==(360,752) and struct.unpack('<II',b[:8])==(368,760)
 assert z.read('braking-before/commands.log')==z.read('braking-after/commands.log')
 commands=z.read('braking-after/commands.log').decode().splitlines();assert len(commands)==198
 assert all(len(line.split(','))==17 and all(float(n)==0 for n in line.split(',')[3:12]) and line.endswith(',0') for line in commands if not line.startswith('scale='))
 assert json.loads(z.read('frontier-red/result.json'))['expected_failure']
 assert 'Retained approach lost' in z.read('frontier-red/test.stderr').decode()
 d=json.loads(z.read('final-linux/result.json'));assert len(d['runs'])==9 and all(r['exit_code']==0 for r in d['runs'])
 memory=z.read('final-linux/memory.stderr').decode();assert '880 allocs, 880 frees' in memory and '0 errors from 0 contexts' in memory and 'in use at exit: 0 bytes' in memory
 d=json.loads(z.read('benchmark/regression.json'));assert d['passed'] and set(d['benchmarks'])=={'navigation-engine','avoidance','path-following'}
 assert all(v['timing']['passed'] and v['timing']['reference_control']['passed'] for v in d['benchmarks'].values())
 assert json.loads(z.read('development-tools.json'))['exit_code']==0
 assert 'reason=3 frames=670 remaining=15.0156965' in z.read('trace/trace-reference.stderr').decode()
 assert 'reason=1 frames=1997 remaining=0.241749421' in z.read('trace/trace-candidate.stderr').decode()
 assert json.loads(z.read('trace/render-final.json'))['exit_code']==0
 assert z.read('trace/speeds-final.png')==(f/'speeds.png').read_bytes()
 c=json.loads(z.read('cognitive/result.json'));assert c['runs'][0]['diagnostics']==[['prepareTracking','113']]
 assert 'clang-diagnostic-double-promotion' in z.read('cognitive/controller_frontier_tests.stdout').decode()
 assert q['cognitive_fixture']=='incomplete; compiler diagnostics retained, not suppressed'
 for source,digest in q['source_sha256'].items():
  raw=z.read('sources/after/'+source).decode().replace('\r\n','\n').encode();assert hashlib.sha256(raw).hexdigest()==digest
  if args.check_source:assert hashlib.sha256((root/source).read_text(encoding='utf-8').encode()).hexdigest()==digest,source
print('Verified: targeted contracts, 4/4 Recast per OS, explicit holds, comparisons, memory and retained limits.')
