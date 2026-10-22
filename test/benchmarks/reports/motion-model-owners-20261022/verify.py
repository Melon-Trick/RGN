from pathlib import Path
import argparse,hashlib,json,re,zipfile,xml.etree.ElementTree as ET

def suite(z,label,count):
 report=json.loads(z.read(label+'/regression.json'));assert report['passed'] and report['tests']==count
 xml=ET.fromstring(z.read(label+'/tests.xml'));assert len(xml.findall('testcase'))==count and not xml.findall('.//failure')

p=argparse.ArgumentParser();p.add_argument('--current',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;proof=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
with zipfile.ZipFile(archive) as z:
 assert set(z.namelist())=={r['path'] for r in proof['files']}
 for r in proof['files']:assert hashlib.sha256(z.read(r['path'])).hexdigest()==r['sha256'],r['path']
 for platform in ['windows','linux']:
  suite(z,platform,19);suite(z,'baseline/'+platform,1);suite(z,'exports/'+platform,1)
  java=z.read(platform+'/java.log');assert b'RGN Java binding test suite passed' in java and b'verifyPublication' in java
  before=z.read('probe/'+platform+'/before/probe.log');after=z.read('probe/'+platform+'/after/probe.log');assert before==after
  assert before.splitlines()[-1]==b'summary,486,7776,0' and len(re.findall(rb'^invalid,',before,re.M))==10
  for role in ['before','after']:
   run=json.loads(z.read('probe/'+platform+'/'+role+'/qualification.json'));assert run['passed'] and run['stdout_sha256']==hashlib.sha256(before).hexdigest()
  assert z.read('csv/'+platform+'/before.csv')==z.read('csv/'+platform+'/after.csv')
 equivalence=json.loads(z.read('source-equivalence.json'));assert equivalence['passed'] and len(equivalence['rows'])==5 and sum(r['tokens'] for r in equivalence['rows'])==1940
 review=json.loads(z.read('review/qualification.json'));assert review['passed'] and len(review['stages'])==6 and all(r['exit_code']==0 for r in review['stages'])
 assert not json.loads(z.read('initial-review/qualification.json'))['passed']
 memory=z.read('memory/memory.log');assert b'ERROR SUMMARY: 0 errors' in memory and b'All heap blocks were freed' in memory and b'97 allocs, 97 frees' in memory and b'suppressed: 0 from 0' in memory
 profile=json.loads(z.read('profile/qualification.json'));assert profile['passed'] and len(profile['runs'])==2
 first,second=profile['runs'];assert first['stdout_sha256']==second['stdout_sha256']
 assert sum(first['inclusive_step_instructions'].values())==sum(second['inclusive_step_instructions'].values())==17988641
 for kind in first['inclusive_step_instructions']:assert abs(first['inclusive_step_instructions'][kind]-second['inclusive_step_instructions'][kind])==440
 inspection=json.loads(z.read('inspection.json'));assert len(inspection['families'])==3
 if args.current:
  for source in proof['sources']:assert (folder.parents[3]/source).read_bytes().replace(b'\r\n',b'\n')==z.read('sources/'+source).replace(b'\r\n',b'\n'),source
print('Verified: 19 contracts/OS and FFM/publication, exports, 486 configurations/7776 bit-identical steps and 10 typed invalid requests per OS, 1940 unchanged implementation tokens, six Clang stages, Memcheck97 allocations freed, equal aggregate step instruction work. Other family inspections are source-only; whole migration not declared complete.')
