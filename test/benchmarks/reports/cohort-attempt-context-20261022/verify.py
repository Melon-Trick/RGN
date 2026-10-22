from pathlib import Path
import argparse,hashlib,json,zipfile,xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('--current',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;proof=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
with zipfile.ZipFile(archive) as z:
 assert set(z.namelist())=={r['path'] for r in proof['files']}
 for r in proof['files']:assert hashlib.sha256(z.read(r['path'])).hexdigest()==r['sha256'],r['path']
 expected=ET.fromstring(z.read('baseline/tests.xml')).find('testcase/system-out').text
 assert 'cohort_inherited_grant_variants=8' in expected
 for host in ['windows','linux']:
  report=json.loads(z.read(host+'/regression.json'));assert report['passed'] and len(report['selected_tests'])==23
  xml=ET.fromstring(z.read(host+'/tests.xml'));assert len(xml.findall('testcase'))==23 and not xml.findall('.//failure')
  actual=next(case.find('system-out').text for case in xml.findall('testcase') if case.get('name')=='rgn.editor-cohort-publication')
  assert actual==expected,(host,actual)
  java=z.read(host+'/java.log');assert b'RGN Java binding test suite passed' in java and b'verifyPublication' in java
 review=json.loads(z.read('review/qualification.json'));assert review['passed'] and len(review['stages'])==12 and all(r['exit_code']==0 for r in review['stages'])
 for role,value in [('0-reference',27),('0-candidate',17)]:assert next(r['value'] for r in review['cognition'][role] if r['function']=='prepareStationaryActorCohort')==value
 memory=json.loads(z.read('memory/qualification.json'));assert memory['passed'] and not memory['runner_jolt_memory_qualified']
 log=z.read('memory/memcheck.log');assert b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed' in log and b'suppressed: 0 from 0' in log
 assert all(r['exit']==0 for r in memory['stages'])
 assert not json.loads(z.read('initial-review/qualification.json'))['passed']
 assert not json.loads(z.read('initial-windows/regression.json'))['passed']
 assert not json.loads(z.read('inconclusive-memory/qualification.json'))['passed']
 if args.current:
  for source in proof['sources']:assert (folder.parents[3]/source).read_bytes().replace(b'\r\n',b'\n')==z.read('sources/'+source).replace(b'\r\n',b'\n'),source
print('Verified: eight characterization cases before/after, 23 contracts and FFM/publication per OS, 12 review stages, targeted real handoffs Memcheck zero errors/leaks. Full Jolt memory remains inconclusive; whole migration open.')
