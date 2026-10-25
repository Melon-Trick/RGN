"""Check frozen witnesses, including incomplete qualification, without a rebuild."""
from pathlib import Path
from zipfile import ZipFile
import csv
import hashlib
import io
import json
import sys
import xml.etree.ElementTree as ET

base = Path(__file__).resolve().parent
root = base.parents[3]
sha = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
assert sha((base / 'evidence.zip').read_bytes()) == q['archive_sha256']
assert sha((base / 'continuation.png').read_bytes()) == q['image_sha256']
with ZipFile(base / 'evidence.zip') as z:
    manifest = json.loads(z.read('members.json'))
    assert len(z.namelist()) == len(set(z.namelist())) == len(manifest) + 1
    assert set(z.namelist()) == {'members.json'} | {r['name'] for r in manifest}
    for row in manifest:
        data = z.read(row['name'])
        assert len(data) == row['bytes'] and sha(data) == row['sha256'], row['name']
    assert sum(r['bytes'] for r in manifest) == q['source_bytes']
    load = lambda p: json.loads(z.read('runs/' + p))
    for name, hashes in q['sources'].items():
        for version, key in (('reference', 'reference'), ('current', 'current')):
            assert sha(z.read('sources/' + version + '/' + name)) == hashes[key]
        if '--check-source' in sys.argv:
            assert sha((root / name).read_bytes()) == hashes['current'], name
    assert z.read('producers/tools/visualization/render_accepted_route_continuation.py') == (base / 'render.py').read_bytes()
    for host, feedback in (
        ('windows', 'inline/windows/20261025-170954-32d540d0/'),
        ('linux', 'inline/linux/feedback/20261025-170954-74543b92/'),
    ):
        result = load(feedback + 'regression.json')
        assert result['passed'] and result['tests'] == 8 and result['publication']
        assert any(s['name'] == 'java' and s['passed'] for s in result['stages'])
        cases = ET.fromstring(z.read('runs/' + feedback + 'tests.xml')).findall('.//testcase')
        assert len(cases) == 8 and not any(c.find(t) is not None for c in cases for t in ('failure', 'error', 'skipped'))
        nominal = load('inline-lab/contracts/' + host + '/results.json')
        assert len(nominal['tests']) == 13 and all(r['exit_code'] == 0 for r in nominal['tests'])
        for row in nominal['tests']:
            if row['name'].startswith('rgn.lab-'):
                s = load('inline-lab/contracts/' + host + '/artifacts/' + row['name'] + '/summary.json')
                assert s['passed'] and all(s['checks'].values())
        variants = load('composed-variants/' + host + '/results.json')
        assert len(variants['tests']) == 16 and sum(r['exit_code'] == 0 for r in variants['tests']) == 15
        refusal = next(r for r in variants['tests'] if r['exit_code'])
        assert refusal['name'] == 'dynamic_interception-maximum_speed-1.1'
        assert not refusal['summary']['checks']['goal_reached']
        corpus = load('corpus/' + host + '/report/regression.json')
        assert corpus['passed'] and len(corpus['historical']) == 2
        assert all('compared=192' in row['stdout'] and len(row['groups']) == 16 for row in corpus['historical'])
        final = load('corpus-inline/' + host + '/results.json')
        assert final['passed'] and final['object_sha256'] == corpus['client_object_sha256']
        for scene, count in (('dungeon', 44), ('undulating', 48)):
            data = z.read('runs/corpus-inline/' + host + '/' + scene + '.csv').decode()
            rows = list(csv.DictReader(io.StringIO(data)))
            requests = {(r['edited'], r['reverse'], r['request']) for r in rows}
            assert len(requests) == count and all(float(r['terminal_error']) == 0 and r['searched'] == '0' for r in rows)
            assert {(r['edited'], r['reverse']) for r in rows} == {('0', '0'), ('0', '1'), ('1', '0'), ('1', '1')}
    red = load('native-reference-red.json')
    assert red['exit_code'] == 1 and red['progress_failures'] == 36 and red['geometry_failures'] == 24
    strict = load('strict-inline/results.json')
    assert strict['passed'] and len(strict['rows']) == 5 and all(r['exit_code'] == 0 for r in strict['rows'])
    memory = load('memory-inline/report/regression.json')
    assert memory['passed'] and sum(r['allocations'] for r in memory['memory']) == 940268
    for row in memory['memory']:
        assert row['allocations'] == row['frees']
        text = z.read('runs/memory-inline/' + row['name'] + '-memcheck.log').decode()
        assert 'ERROR SUMMARY: 0 errors' in text and 'in use at exit: 0 bytes in 0 blocks' in text
    bench = load('bench/native-filesystem-report/regression.json')
    assert not bench['passed']
    contracts = [s for s in bench['stages'] if s['name'].startswith('contract-')]
    assert len(contracts) == 21 and all(s['passed'] for s in contracts)
    assert bench['failures'] == [dict(name='world-state', stage='controlled-timing', verdict='inconclusive')]
    assert sum(r['candidate_sha256'] != r['reference_sha256'] for r in bench['links'].values()) == 7
    assert len(bench['benchmarks']) == 8
    for name, entry in bench['benchmarks'].items():
        assert all(len(rows) == 8 for rows in entry['samples'].values())
        assert entry['timing']['candidate_within_limit']
        assert entry['timing']['verdict'] == ('inconclusive' if name == 'world-state' else 'passed')
        if name == 'ground-streaming':
            assert entry['internal_timer']['passed']
    bound = load('refusal-probe/windows/results.json')['bound']
    assert bound['step'] == 212 and bound['maximum_endpoint_clearance'] < bound['required_radius']
    assert abs(bound['maximum_endpoint_clearance'] - sum(bound[k] for k in ('coast_clearance', 'endpoint_ball_radius', 'rounding_slack'))) < 1e-12
    receipt = json.loads((base / 'retirement-windows.json').read_text(encoding='utf-8'))
    assert receipt['removed'] and receipt['bytes'] == sum(r['bytes'] for r in receipt['files'])
    by_name = {r['name']: r for r in manifest}
    for row in receipt['files']:
        assert row['path'].endswith('.ndjson') and row['member'].startswith('runs/')
        assert row['sha256'] == by_name[row['member']]['sha256']
        assert row['bytes'] == by_name[row['member']]['bytes']
print('Verified: finite functional witnesses, unchanged gates, retained physical refusal and inconclusive world-state timing.')
