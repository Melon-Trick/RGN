from pathlib import Path
import hashlib,json
p=Path(__file__).resolve().parent
v=json.loads((p/'qualification.json').read_text())
assert set(v['platforms'])=={'windows','linux'} and v['native_tests_executed']==0
for r in v['platforms'].values():
 raw=(p/r['log']).read_bytes()
 assert hashlib.sha256(raw).hexdigest()==r['sha256']
 assert r['tests']==18 and b'Ran 18 tests' in raw and raw.rstrip().endswith(b'OK')
 assert all(s['passed'] for s in r['stages'])
 assert [s['name'] for s in r['stages']]==['diff','revision','python-test_development_scopes']
print('Verified18 exact-file Python tests/OS; no native suite.')
