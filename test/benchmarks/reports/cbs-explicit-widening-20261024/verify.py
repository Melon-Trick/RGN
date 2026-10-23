"""Verify scoped compiler-clarity evidence; no global lint qualification."""
from pathlib import Path
import argparse,hashlib,json,zipfile
parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
folder=Path(__file__).resolve().parent;sha=lambda data:hashlib.sha256(data).hexdigest();q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert q['passed'] and len(q['categories'])==5
assert sha((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with zipfile.ZipFile(folder/'evidence.zip') as z:
    manifest=json.loads(z.read('manifest.json'));assert set(z.namelist())==set(manifest)|{'manifest.json'}
    for name,r in manifest.items():
        data=z.read(name);assert len(data)==r['bytes'] and sha(data)==r['sha256'],name
    for r in q['sources']:
        for role in ['before','after']:assert sha(z.read('sources/'+role+'/'+r['path']))==r[role+'_sha256']
        if args.check_source:assert sha((folder.parents[3]/r['path']).read_bytes().replace(b'\r\n',b'\n'))==r['after_sha256']
    assert q['compiler']['before_errors']==14 and q['compiler']['sites']==8 and q['compiler']['after_errors']==0
    for r in q['development'].values():
        raw=json.loads(z.read(r['path']));assert raw['passed'] and raw['tests']==2
    identity=json.loads(z.read(q['identity']['path']));assert identity['objects_identical'] and identity['archives_identical']
    assert all(r['identical'] for r in identity['rows'] if r['kind'] in ['object','archive'])
    raw=json.loads(z.read(q['tidy']['path']));assert raw['rows'][0]['exit']==0 and raw['rows'][1]['exit']!=0
    assert not q['limits']['global_lint_qualified'] and q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102
print('Five scoped categories verified;14Clangdiagnostics resolved; global/IndexedAdjacency debts remain open.')
