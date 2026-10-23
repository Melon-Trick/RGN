"""Verify the complete red inventory; this does not assert lint cleanliness."""
from pathlib import Path
import collections,hashlib,json,zipfile
root=Path(__file__).resolve().parent
q=json.loads((root/'qualification.json').read_text(encoding='utf-8')); sha=lambda d:hashlib.sha256(d).hexdigest()
assert q['inventory_complete'] and not q['lint_passed'] and len(q['categories'])==4
assert sha((root/'evidence.zip').read_bytes())==q['evidence_sha256']
with zipfile.ZipFile(root/'evidence.zip') as z:
 manifest=json.loads(z.read('archive-manifest.json'));assert set(z.namelist())==set(manifest)|{'archive-manifest.json'}
 for n,r in manifest.items():
  d=z.read(n);assert len(d)==r['bytes'] and sha(d)==r['sha256'],n
 m=json.loads(z.read('manifest.json')); s=json.loads(z.read('summary.json')); rows=[json.loads(x) for x in z.read('results.jsonl').decode().splitlines()]
 assert len(rows)==q['total']==804 and len({r['source'] for r in rows})==804
 assert set(m['sources'])=={r['source'] for r in rows} and sum(r['commands'] for r in m['sources'].values())==q['commands']==833
 assert sum(r['exit_code']==0 for r in rows)==q['passed_files']==678
 assert sum(r['exit_code']!=0 for r in rows)==q['failed_files']==126
 assert not s['changed_sources'] and not any(r['timeout'] for r in rows)
 assert sha(z.read('config.yaml'))==m['config_sha256'] and sha(z.read('compile_commands.json'))==m['database_sha256']
 unique={json.dumps(d,sort_keys=True):d for r in rows for d in r['diagnostics']}
 assert len(unique)==q['unique_diagnostics'] and list(sorted(unique))==sorted(json.dumps(d,sort_keys=True) for d in s['unique_diagnostics'])
 for r in rows:assert 'logs/%04d.txt'%r['index'] in manifest
 assert len(s['not_configured'])==11 and sum(r['legacy_excluded'] for r in rows)==51
 assert json.loads(z.read(q['documentation_feedback']))['passed']
 h=json.loads(z.read('historical-reconciliation.json'));assert len(h)==21
 assert dict(collections.Counter(r['status'] for r in h))==q['historical_statuses']
print('Inventory complete:804files/833recipes;678pass/126fail; raw findings retained. Global lint remains open.')
