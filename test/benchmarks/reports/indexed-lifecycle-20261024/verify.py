"""Verify scoped IndexedAdjacency evidence; --check-source checks the owned files too."""
from pathlib import Path
import argparse,hashlib,json,zipfile
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');args=p.parse_args();folder=Path(__file__).resolve().parent;sha=lambda d:hashlib.sha256(d).hexdigest()
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'));assert q['passed'] and len(q['categories'])==5
assert sha((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with zipfile.ZipFile(folder/'evidence.zip') as z:
    manifest=json.loads(z.read('manifest.json'));assert set(z.namelist())==set(manifest)|{'manifest.json'}
    for n,r in manifest.items():
        d=z.read(n);assert len(d)==r['bytes'] and sha(d)==r['sha256'],n
    for r in q['sources']:
        for role in ['before','after']:assert sha(z.read('sources/'+role+'/'+r['path']))==r[role+'_sha256']
        if args.check_source:assert sha((folder.parents[3]/r['path']).read_bytes().replace(b'\r\n',b'\n'))==r['after_sha256']
    for r in q['development'].values():
        d=json.loads(z.read(r['path']));assert d['passed'] and d['tests']==4
    r=q['review'];d=json.loads(z.read(r['path']));assert all(row['exit']==0 for row in d['rows']) and r['before_errors']==11 and r['after_errors']==0
    assert r['targeted_test_annotations']==4 and r['global_rules_unchanged'] and r['test_body_and_assertions_unchanged']
    d=json.loads(z.read(q['mutants']['path']));assert d['passed'] and len(d['rows'])==6 and all(row['passed'] for row in d['rows'])
    assert [r['exit'] for r in d['rows'] if r['case']=='unsafe-noexcept']==[-6]
    d=json.loads(z.read(q['identity']['path']));assert d['objects_identical'] and d['archives_identical']
    assert sum(r['kind']=='object' for r in d['rows'])==16
    assert json.loads(z.read(q['memory']['path']))['passed']
    assert not q['limits']['global_lint_qualified'] and q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102
print('Five scoped categories verified;11diagnostics classified/resolved; assertions and admission preserved; global lint remains open.')
