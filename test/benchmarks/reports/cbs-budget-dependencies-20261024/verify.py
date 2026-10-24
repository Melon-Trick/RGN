"""Verify scoped dependency cleanup; no global lint claim."""
from pathlib import Path
import argparse,json,hashlib,zipfile
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;sha=lambda d:hashlib.sha256(d).hexdigest();q=json.loads((folder/'qualification.json').read_text())
assert q['passed'] and len(q['categories'])==4 and not q['limits']['global_lint_qualified']
assert sha((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
body=lambda d:'\n'.join(line for line in d.decode().splitlines() if line.strip() and not line.startswith('#include'))
with zipfile.ZipFile(folder/'evidence.zip') as z:
 m=json.loads(z.read('manifest.json'));assert set(z.namelist())==set(m)|{'manifest.json'}
 for n,r in m.items():
  d=z.read(n);assert len(d)==r['bytes'] and sha(d)==r['sha256']
 assert json.loads(z.read(q['documentation_feedback']))['passed']
 for r in q['sources']:
  before=z.read('sources/before/'+r['path']);after=z.read('sources/after/'+r['path']);assert sha(before)==r['before_sha256'] and sha(after)==r['after_sha256'] and body(before)==body(after)
  if args.check_source:assert sha((folder.parents[3]/r['path']).read_bytes().replace(b'\r\n',b'\n'))==r['after_sha256']
 for path in q['native'].values():
  d=json.loads(z.read(path));assert d['passed'] and d['tests']==4
 rows=json.loads(z.read(q['identity']));assert len(rows)==8 and all(r['identical'] and r['sha256']==r['after_sha256'] for r in rows) and sum(r['kind']=='object' for r in rows)==6
 errors=lambda role:sum(': error:' in line for n in m if n.startswith('runs/'+role+'-review/') and n.endswith('.log') for line in z.read(n).decode().splitlines())
 assert errors('before')==q['diagnostics_before']==12 and errors('after')==q['diagnostics_after']==0
 assert len(json.loads(z.read('runs/before-review/receipt.json')))==3 and all(r['exit']==0 for r in json.loads(z.read('runs/after-review/receipt.json')))
 assert q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102
print('Four categories verified:12diagnostics removed,three bodies/six objects/two complete archives unchanged;four contracts before/after on both OS.')
