"""Verify CBS test declaration cleanup without claiming global lint cleanliness."""
from pathlib import Path
import argparse,hashlib,json,zipfile
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;sha=lambda d:hashlib.sha256(d).hexdigest();q=json.loads((folder/'qualification.json').read_text());assert q['passed'] and len(q['categories'])==5 and not q['limits']['production_changed'] and not q['limits']['global_lint_qualified']
body=lambda d:'\n'.join(line for line in d.decode().splitlines() if line.strip() and not line.startswith('#include'))
with zipfile.ZipFile(folder/'evidence.zip') as z:
 m=json.loads(z.read('manifest.json'));assert set(z.namelist())==set(m)|{'manifest.json'} and sha((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
 for n,r in m.items():
  d=z.read(n);assert len(d)==r['bytes'] and sha(d)==r['sha256']
 assert json.loads(z.read(q['documentation_feedback']))['passed']
 for r in q['sources']:
  for role in ['before','after']:
   name='sources/'+role+'/'+r['path'];h=r[role+'_sha256'];assert (name in m)==(h is not None)
   if h is not None:assert sha(z.read(name))==h
  if args.check_source:
   path=folder.parents[3]/r['path']
   assert path.exists()==(r['after_sha256'] is not None)
   if path.exists():assert sha(path.read_bytes().replace(b'\r\n',b'\n'))==r['after_sha256']
 for path in ['native/tests/cbs_budget_contract_tests.cpp','native/tests/cbs_domain_contract_tests.cpp','native/tests/cbs_pair_cost_support_tests.cpp']:
  before=z.read('sources/before/'+path);after=z.read('sources/after/'+path)
  if path.endswith('cbs_domain_contract_tests.cpp'):before=before.replace(b'namespace cbs_test {\nvoid budgetContracts();\n}\n',b'')
  assert body(before)==body(after),path
 path='native/tests/cbs_pair_work_eligibility_fixture.h';before=z.read('sources/before/'+path);after=z.read('sources/after/'+path)
 for line in ['    // Force the generic domain to construct each prepare workspace in place.','    ~OwnedSnapshotPassWork() = default;','    OwnedSnapshotPassWork(OwnedSnapshotPassWork&&) = delete;','    OwnedSnapshotPassWork& operator=(OwnedSnapshotPassWork&&) = delete;']:after=after.replace((line+'\n').encode(),b'')
 assert before==after
 for n in q['native'].values():
  d=json.loads(z.read(n));assert d['passed'] and d['tests']==4
 for system in ['windows','linux']:
  a=json.loads(z.read(q['traits'][system+'_before']));b=json.loads(z.read(q['traits'][system+'_after']));assert a['compile_exit']==b['compile_exit']==a['exit']==b['exit']==0 and a['stdout']==b['stdout']=='1552 8 0 0 0 0 1 1\n'
 rows=json.loads(z.read(q['identity']));assert len(rows)==8 and all(r['identical'] and r['sha256']==r['after_sha256'] for r in rows) and sum(r['kind']=='object' for r in rows)==6
 errors=lambda role:sum(': error:' in line for n in m if n.startswith('runs/'+role+'-review/') and n.endswith('.log') for line in z.read(n).decode().splitlines())
 assert errors('before')==8 and errors('after')==0 and all(r['exit']==0 for r in json.loads(z.read('runs/after-review/receipt.json')))
 assert q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102
print('Five categories verified:8diagnostics resolved;shared entry contract retained;layout/ownership,six test objects and native archives unchanged;16existing test runs.')
