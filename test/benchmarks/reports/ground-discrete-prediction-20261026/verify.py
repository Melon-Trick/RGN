"""Verify retained targeted evidence; never infer a whole-project qualification."""
from pathlib import Path
import argparse,hashlib,json,zipfile
parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
folder=Path(__file__).parent;root=folder.resolve().parents[3];q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'));archive=folder/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 core=json.loads(z.read(q['windows']['core_report']));consumers=json.loads(z.read(q['windows']['consumer_report']))
 assert core['passed'] and core['selected_tests']==['rgn.movement-controller']
 assert consumers['passed'] and set(consumers['selected_tests'])=={'rgn.motion-route','rgn.action-lifecycle','rgn.intent-controller-capture'}
 before=z.read('before-path/20261026-212358-f1ab403a/tests.log').decode();assert 'Discrete prediction failed:' in before and 'rgn.ground-trajectory' in before
 memory=json.loads(z.read('memory-linux/result.json'));assert memory['passed'] and memory['exit_code']==0 and memory['arrived']
 assert 'ERROR SUMMARY: 0 errors' in z.read('memory-linux/memcheck.log').decode()
 linux=json.loads(z.read(q['linux']['report']));actions=json.loads(z.read(q['linux']['actions_report']))
 assert linux['passed'] and linux['selected_tests']==q['linux']['selected_tests'] and len(linux['selected_tests'])==5
 assert actions['passed'] and actions['journeys']==q['linux']['journeys']==q['windows']['after']
 assert len(q['strict'])==3 and all(row['exit_code']==0 for row in q['strict'])
 for key,expected in [('before',6),('after',5)]:
  rows=[json.loads(line.split('=',1)[1]) for line in z.read('diagnosis/stdout'+('-after' if key=='after' else '')+'.log').decode().splitlines() if line.startswith('action_journey=')]
  assert rows==q['windows'][key] and len(rows)==2 and all(row['state']==expected for row in rows)
  if key=='after':assert all(row['executions']==1 and row['acknowledged']==1 and row['steps']==4641 for row in rows)
if args.check_source:
 for relative,sha in q['source_sha256'].items():assert hashlib.sha256((root/relative).read_bytes()).hexdigest()==sha,relative
assert q['variants']==48 and q['reactive_horizon_checks']==4
print('Verified targeted Windows controller, direct consumers, two corrected journeys, strict review and Linux object memory probe; configured Linux SDK five-contract/two-journey qualification complete; no whole-project or installation claim.')
