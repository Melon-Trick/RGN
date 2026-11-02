from pathlib import Path
import hashlib,json,zipfile

p=Path(__file__).resolve().parent;q=json.loads((p/'qualification.json').read_text())
sha=lambda raw:hashlib.sha256(raw).hexdigest()
assert q['native_tests_executed']==0 and set(q['platforms'])=={'windows','linux'}
expected=['navigation-service','movement-controller','engine-driven','engine-driven-interruption','lab-physics-branch']
assert q['selection']=={'targets':['rgn.'+n for n in expected],'tests':expected,'java':False,'python':False}
for item in q['platforms'].values():
    raw=(p/item['log']).read_bytes();assert sha(raw)==item['sha256'] and item['tests']==19
    assert b'Ran 19 tests' in raw and raw.rstrip().endswith(b'OK')
    assert all(r['passed'] for r in item['stages'])
    assert [r['name'] for r in item['stages']]==['diff','revision','python-test_development_scopes']
assert sha((p/'windows-temp-refusal.log').read_bytes())==q['temp_refusal_sha256']
assert sha((p/q['archive']['path']).read_bytes())==q['archive']['sha256']
with zipfile.ZipFile(p/q['archive']['path']) as archive:
    assert set(archive.namelist())==set(q['archive']['files'])
    for name,item in q['archive']['files'].items():
        raw=archive.read(name);assert len(raw)==item['bytes'] and sha(raw)==item['sha256']
print('Verified19 exact-file Python tests/OS;five planned direct CTests;no native suite.')
