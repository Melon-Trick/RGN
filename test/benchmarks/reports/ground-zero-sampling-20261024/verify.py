"""Verify the scoped Ground fix and every retained corpus capture; no global qualification."""
from pathlib import Path
import argparse,collections,copy,hashlib,io,json,re,tarfile,zipfile
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;sha=lambda d:hashlib.sha256(d).hexdigest();q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert q['passed'] and len(q['categories'])==5 and not q['limits']['global_lint_qualified']
assert sha((folder/'evidence.zip').read_bytes())==q['evidence_sha256'] and sha((folder/'journey.png').read_bytes())==q['visual_sha256']
def ledger(rows,reference,candidate):
 assert len(rows)==9 and reference!=candidate
 for case in ['dungeon-walk','nav_test-walk','undulating-walk','undulating-links']:
  before=next(r for r in rows if r['name']==case+'-reference');after=next(r for r in rows if r['name']==case+'-candidate')
  assert before['command'][0]==reference and after['command'][0]==candidate
  assert before['command'][1:5]==after['command'][1:5]
  assert before['exit']==after['exit']==0 and not before['timeout'] and not after['timeout']
def corpus_name(path):
 first,tail=path.replace(chr(92),'/').split('/',1);return 'corpus/'+('windows' if first=='corpus-windows' else 'linux')+'/'+tail
with zipfile.ZipFile(folder/'evidence.zip') as z:
 manifest=json.loads(z.read('manifest.json'));assert set(z.namelist())==set(manifest)|{'manifest.json'}
 for n,r in manifest.items():
  d=z.read(n);assert len(d)==r['bytes'] and sha(d)==r['sha256'],n
 assert json.loads(z.read(q['documentation_feedback']))['passed']
 for r in q['sources']:
  assert sha(z.read('sources/after/'+r['path']))==r['after_sha256']
  if r['before_sha256'] is not None:assert sha(z.read('sources/before/'+r['path']))==r['before_sha256']
  if args.check_source:assert sha((folder.parents[3]/r['path']).read_bytes().replace(b'\r\n',b'\n'))==r['after_sha256']
 for name,path in q['development'].items():
  d=json.loads(z.read(path))
  if name.startswith('native_'):assert d['tests']==20 and next(s for s in d['stages'] if s['name']=='tests')['passed']
  else:assert d['passed']
 assert all(r['identical'] for r in json.loads(z.read('metadata/test-import-identity.json')))
 runs=json.loads(z.read('runs/instrumented/receipt.json'));assert next(r for r in runs if r['name']=='matrix-before')['exit']!=0 and next(r for r in runs if r['name']=='matrix-after')['exit']==0
 assert 'stack-buffer-overflow' in z.read('runs/instrumented/matrix-before.log').decode() and 'detail_sampling_builds=720 routes=1440 retained_replacements=144' in z.read('runs/instrumented/matrix-after.log').decode()
 final_review=next(n for n in manifest if n.startswith('runs/rgn-zero-sampling-final-review-') and n.endswith('/receipt.json'));assert all(r['exit']==0 for r in json.loads(z.read(final_review)))
 initial_review=next(n for n in manifest if n.startswith('runs/rgn-zero-sampling-review-') and n.endswith('/receipt.json'));review_rows=json.loads(z.read(initial_review));assert review_rows[0]['exit']==0
 c_after=initial_review.rsplit('/',1)[0]+'/2.log'
 diagnostics=lambda raw:sorted(line for line in raw.decode().splitlines() if ': error:' in line)
 assert len(diagnostics(z.read(c_after)))==4 and diagnostics(z.read(c_after))==diagnostics(z.read('before-clang-c-api.log'))
 mem=z.read('runs/memcheck.log').decode();assert '156,020 allocs, 156,020 frees' in mem and 'ERROR SUMMARY: 0 errors' in mem and 'in use at exit: 0 bytes in 0 blocks' in mem
 benchmark=json.loads(z.read(q['benchmarks']['path']));assert benchmark['passed'] and not benchmark['failures'] and len(benchmark['rows'])==21 and sum(r['identical'] for r in benchmark['rows'])==18
 assert sum(r['name'].startswith('absolute-') and r['passed'] for r in benchmark['stages'])==42
 assert all(r['timing']['passed'] and r['timing']['reference_control']['passed'] for r in benchmark['benchmarks'].values())
 review=json.loads(z.read(q['corpus']['identity_review']));assert len(review)==8 and sum(r['pairs'] for r in review)==280
 expected={};maps={}
 for r in review:
  assert r['stdout_identical'] and not r['collisions'] and not r['unreviewed_differences']
  system='windows' if Path(r['folder']).name=='corpus-windows' or r['folder'].endswith('corpus-windows') else 'linux'
  mapping={int(k):v for k,v in r['mapping'].items()};assert len(mapping)==len(set(mapping.values()));maps[(system,r['case'])]=mapping
  for pair in r['normalized']:
   for role in ['reference','candidate']:expected[corpus_name(pair[role])]=pair['normalized_sha256']
 inner=json.loads(z.read(q['corpus']['manifest']));seen=set();checked=set();main={};initial={}
 with tarfile.open(fileobj=io.BytesIO(z.read('corpus.tar.xz')),mode='r|xz') as tar:
  for member in tar:
   assert member.isfile() and member.name in inner
   content=tar.extractfile(member).read();record=inner[member.name];assert len(content)==record['bytes'] and sha(content)==record['sha256'];seen.add(member.name)
   parts=member.name.split('/');system=parts[1]
   if member.name=='corpus/'+system+'/receipt.json':main[system]=json.loads(content)
   if member.name=='corpus/'+system+'/candidate-control-records/initial-receipt.json':initial[system]=json.loads(content)
   if member.name not in expected:continue
   doc=json.loads(content);timing=doc.pop('timings_ms');assert set(timing)<= {'reference_build','reference_query','stream_build','stream_query'}
   match=re.match(r'(dungeon-walk|nav_test-walk|undulating-walk|undulating-links)-(reference|candidate)-capture',parts[-1]);assert match
   case,role=match.groups();mapping=maps[(system,case)]
   for key in ['reference','streamed']:
    for cell in doc[key]['corridor']:
     if role=='reference':cell['source']=mapping[cell['source']]
     else:assert cell['source'] in set(mapping.values())
   assert sha(json.dumps(doc,sort_keys=True,separators=(',',':')).encode())==expected[member.name],member.name
   checked.add(member.name)
 assert seen==set(inner) and checked==set(expected) and len(checked)==560
 for system,rows in main.items():
  ref=next(r for r in rows if r['name']=='dungeon-walk-reference')['command'][0];cand=next(r for r in rows if r['name']=='dungeon-walk-candidate')['command'][0];ledger(rows,ref,cand)
  mutants=[initial[system]];bad=copy.deepcopy(rows);next(r for r in bad if r['name']=='dungeon-walk-reference')['command'][0]=cand;mutants.append(bad)
  bad=copy.deepcopy(rows);next(r for r in bad if r['name']=='dungeon-walk-candidate')['timeout']=True;mutants.append(bad)
  bad=copy.deepcopy(rows);next(r for r in bad if r['name']=='nav_test-walk-candidate')['command'][2]='1';mutants.append(bad)
  for bad in mutants:
   try:ledger(bad,ref,cand)
   except AssertionError:pass
   else:raise AssertionError('invalid historical ledger accepted')
  binary=json.loads(z.read('metadata/binaries-'+system+'.json'));assert binary['reference_executable_sha256']!=binary['candidate_executable_sha256'] and binary['reference_archive_sha256']!=binary['candidate_archive_sha256']
 native=json.loads(z.read('visual/native.json'));assert native['navigation']=='succeeded' and native['physics']=='not_simulated' and all(a['arrival_s'] is not None for a in native['agents'])
 assert q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102 and q['limits']['active_tickets']==11
print('Five scoped categories verified:720builds/OS,20native+6Studio contracts/OS,Java/FFM,ASan/UBSan,Memcheck,280paired captures and21benchmarks. Global debts remain open.')
