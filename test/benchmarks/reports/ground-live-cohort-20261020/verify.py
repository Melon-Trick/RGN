"""Check captured identities and conflict witnesses without promoting forecasts to arrivals."""
import hashlib
import json
from pathlib import Path
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from gui_parity import behavior


def verify(folder):
    proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
    path = folder / proof['archive']['file']
    assert path.stat().st_size == proof['archive']['bytes']
    assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
    assert hashlib.sha256((folder / 'forecasts.png').read_bytes()).hexdigest() == proof['image_sha256']
    with ZipFile(path) as archive:
        expected = {row['name']: row for row in proof['manifest']}
        assert len(expected) == len(proof['manifest']) == len(archive.namelist())
        assert set(archive.namelist()) == set(expected)
        for name, row in expected.items():
            value = archive.read(name)
            assert len(value) == row['bytes']
            assert hashlib.sha256(value).hexdigest() == row['sha256']
        def read(name):
            return json.loads(archive.read(name))
        baseline = read('reference/report.json')
        final = read('capture/final.json')
        assert behavior(final) == behavior(baseline)
        for label, prefix in [('publication', 'capture/publication'), ('rest', 'capture-rest/rest')]:
            report = read(prefix + '.json')
            assert all(a['trail'] == b['trail'][:report['steps'] + 1]
                       for a, b in zip(report['agents'], baseline['agents']))
        rest = read('capture-rest/rest.json.probe.json')
        terminal = read('capture/final.json.probe.json')
        assert len(rest['rows']) == 15 and len(rest['fixed']) == 49
        assert all(row['initial']['velocity'] == row['initial']['acceleration'] == [0, 0, 0]
                   for row in rest['rows'])
        for name in ['capture-rest/rest.json.probe.json', 'capture/publication.json.probe.json',
                     'capture/final.json.probe.json']:
            assert all(row['public_trace_identical'] and row['status'] == 0 for row in read(name)['rows'])
        assert len(terminal['rows']) == 3 and len(terminal['fixed']) == 61
        assert {row['actor'] for row in terminal['rows']} == {42, 55, 58}
        assert [row['steps'] for row in terminal['rows']] == [338, 168, 390]
        for label, moving, fixed, tubes in [('rest', 15, 0, 14), ('publication', 18, 0, None), ('final', 1, 4, None)]:
            audit = read('overlaps/' + label + '.json')
            assert len(audit['moving']) == moving and len(audit['fixed']) == fixed
            if tubes is not None:
                assert len(audit['initial_tube']) == tubes
            assert all(row['parked']['first_interior']['sign'] == -1 and row['parked']['interior_segments'] > 0
                       for row in audit['moving'] + audit['fixed'])
        audit = read('overlaps/final.json')
        assert {(r['a'], r['b']) for r in audit['moving']} == {(42, 58)}
        assert {(r['a'], r['b']) for r in audit['fixed']} == {(55, 7), (55, 23), (55, 27), (55, 39)}
        new_fixed = {row['index'] for row in terminal['fixed']} - {row['index'] for row in rest['fixed']}
        assert len(new_fixed) == 12 and {7, 23, 27, 39} <= new_fixed
        cbs = read('coordinate/result.json')
        assert cbs['status'] == 2 and cbs['conflict'] == 2 and cbs['other'] == 53 and cbs['seconds'] == 0
        assert cbs['schedules'] == [] and cbs['factor'] == 1.25 and cbs['delay_steps'] == 100
        assert cbs['maximum_seconds'] == 1 and cbs['maximum_bytes'] == 67108864
        for name in ['capture', 'capture-rest', 'overlaps', 'coordinate']:
            assert read(name + '/qualification.json')['passed']
        assert proof['navigation_bindings_configuration_unchanged'] and not proof['large_ground_delivery_qualified']
    print('Verified: 15 isolated forecasts, 15 initial conflicting pairs, four new fixed conflicts; Ground remains open')


if __name__ == '__main__':
    verify(Path(__file__).resolve().parent)
