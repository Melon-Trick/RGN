"""Verify the frozen I/O correction without rebuilding the SDK or repeating physics."""
from pathlib import Path
from zipfile import ZipFile
import hashlib
import json
import sys
import xml.etree.ElementTree as ET

base = Path(__file__).resolve().parent
root = base.parents[3]
sha = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
assert sha((base / 'evidence.zip').read_bytes()) == q['archive_sha256']
with ZipFile(base / 'evidence.zip') as z:
    manifest = json.loads(z.read('members.json'))
    assert set(z.namelist()) == {'members.json'} | {r['name'] for r in manifest}
    assert len(z.namelist()) == len(manifest) + 1
    for row in manifest:
        data = z.read(row['name'])
        assert len(data) == row['bytes'] and sha(data) == row['sha256'], row['name']
    for name, digest in q['sources'].items():
        assert sha(z.read('sources/' + name)) == digest
        if '--check-source' in sys.argv:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == q['source_git_normalized_sha256'][name], name
    load = lambda p: json.loads(z.read('runs/' + p))
    red = load(q['red'])
    assert not red['passed'] and any(s['name'] == 'build' and s['passed'] for s in red['stages'])
    assert any(s['name'] == 'tests' and not s['passed'] for s in red['stages'])
    assert b'second capture must overwrite' in z.read('runs/' + q['red'].rsplit('/', 1)[0] + '/tests.log')
    for host, path in q['feedback'].items():
        result = load(path)
        assert result['passed'] and result['tests'] == 1
        assert result['selected_tests'] == ['rgn.lab-scenario-file']
        cases = ET.fromstring(z.read('runs/' + path.rsplit('/', 1)[0] + '/tests.xml')).findall('.//testcase')
        assert len(cases) == 1 and not any(cases[0].find(t) is not None for t in ('failure', 'error', 'skipped'))
        consumer = load('consumer/' + host + '/report/regression.json')
        assert consumer['passed'] and len(consumer['replays']) == 4
        assert consumer['build_report'] == path
        assert consumer['build_report_sha256'] == sha(z.read('runs/' + path))
        assert {(r['scenario'], r['attempt']) for r in consumer['replays']} == {
            (name, attempt) for name in ('aerial_slalom', 'procedural_hills') for attempt in range(2)
        }
        for row in consumer['replays']:
            assert row['summary']['passed'] and all(row['summary']['checks'].values())
        refusal = consumer['self_copy']
        assert refusal['exit_code'] == refusal['expected_exit_code'] == 2 and refusal['input_preserved']
        assert b'cannot copy scenario' in z.read('runs/consumer/' + host + '/self-copy.log')
        assert len(consumer['sdk_sha256']) == 64
    strict = load('strict/results.json')
    assert strict['passed'] and len(strict['rows']) == 3 and all(r['exit_code'] == 0 for r in strict['rows'])
    unit = load('unit-scopes.json')
    assert unit['exit_code'] == 0 and 'Ran 9 tests' in unit['stdout'] and 'OK' in unit['stdout']
    scopes = load('scope-preservation.json')
    assert scopes['unchanged_scopes'] == 89 and scopes['new_scope']['tests'] == ['lab-scenario-file']
    by_name = {r['name']: r for r in manifest}
    for host in ('windows', 'linux'):
        retired = json.loads((base / ('retirement-' + host + '.json')).read_text(encoding='utf-8'))
        assert retired['removed'] and retired['bytes'] == sum(r['bytes'] for r in retired['files'])
        for row in retired['files']:
            assert row['sha256'] == by_name[row['member']]['sha256']
            assert row['bytes'] == by_name[row['member']]['bytes']
print('Verified: red/green capture, aliases, platform refusals, eight physical replays and unchanged native archives.')
