"""Verify the retained early-admission diagnosis, not general Ground success."""
import argparse
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    digest = lambda value: hashlib.sha256(value).hexdigest()
    meta = json.loads((folder/'qualification.json').read_text())
    assert digest((folder/'evidence.zip').read_bytes()) == meta['archive_sha256']
    assert digest((folder/'early-admission.png').read_bytes()) == meta['visual_sha256']
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        assert len(archive.namelist()) == len(set(archive.namelist()))
        assert set(archive.namelist()) == set(meta['entries'])
        for name, expected in meta['entries'].items():
            assert digest(archive.read(name)) == expected, name
        load = lambda name: json.loads(archive.read(name))
        receipt = load('diagnostic/receipt.json')
        assert receipt['observations_complete'] and not receipt['native_object_substitution']
        assert all(stage['exit_code'] == 0 for stage in receipt['stages'])
        audit = load('audit.json')
        assert audit['passed'] and not audit['production_modified'] and audit['large_ground_cases_closed'] == 0
        cpu = set(audit['excluded_cpu_names'])
        assert cpu == {'build_ms','build_phases_ms','calculation_ms','ground_stages_ns','last_audit_ms',
                       'last_check_ms','last_step_ms','query_ms','recovery_ms'}

        def facts(value):
            if isinstance(value, dict): return {key: facts(item) for key, item in value.items() if key not in cpu}
            if isinstance(value, list): return [facts(item) for item in value]
            return value

        def f32(value): return struct.unpack('f', struct.pack('f', value))[0]

        def contacts(physical, margin):
            physical = [row for row in physical if row['enabled']]
            counts = [0, 0]
            for i, a in enumerate(physical):
                for b in physical[:i]:
                    distance = sum((Fraction(x)-Fraction(y))**2 for x, y in zip(a['center'], b['center']))
                    body = Fraction(a['radius'])+Fraction(b['radius'])
                    expanded = Fraction(f32(a['radius']+(margin if a['moving'] else 0)))+Fraction(f32(b['radius']+(margin if b['moving'] else 0)))
                    counts[0] += distance <= body*body
                    counts[1] += distance <= expanded*expanded
            return counts

        expected = [('forward',445,74,911),('reverse',447,76,905),('shuffle-19',445,82,841)]
        for name, stall, pairs, steps in expected:
            prefix = 'diagnostic/'+name+'/'
            diagnosis = load(prefix+'diagnosis.json')
            scene = load('inputs/'+name+'.json')
            assert digest(archive.read('inputs/'+name+'.json')) == receipt[name+'_input_sha256']
            margin = f32(scene['reservations']['tracking_margin'])
            assert margin == audit['margin']
            assert diagnosis['initial']['reservation_contacts'] == diagnosis['initial']['physical_contacts'] == 0
            assert diagnosis['first_contact']['frame'] == 272 < stall == diagnosis['first_stall']['frame']
            for label, filename, count in [('first_contact','first-contact-physical.json',1),
                                           ('first_stall','first-stall-physical.json',pairs)]:
                actual = contacts(load(prefix+filename), margin)
                assert actual == [0, count]
                assert diagnosis[label]['geometry']['physical_contacts'] == 0
                assert diagnosis[label]['geometry']['reservation_contacts'] == count
            assert archive.read(prefix+'before-braking-physical.json') == archive.read(prefix+'first-stall-physical.json')
            braking = diagnosis['first_stall']['braking']
            assert braking['complete'] and braking['steps'] == steps <= braking['step_cap'] == 16384
            assert all(row.get('status', 0) == 0 for row in braking['members'])
            assert braking['certificate']['status'] == 2 and braking['certificate']['seconds'] == 0
            report = facts(load(prefix+'first-stall-report.json'))
            assert report == facts(load('repeat/'+name+'.json'))
            if name != 'shuffle-19':
                old = facts(load('historical/'+name+'.json'))
                a, b = report['scene']['stationary_cohort'], old['scene']['stationary_cohort']
                changed = {key for key in a.keys()|b.keys() if a.get(key) != b.get(key)}
                assert changed == set(audit['historical_capture_permission_fields'])
                assert not a['enabled'] and b['enabled']
                for key in changed: a[key] = b[key]
                assert report == old
    if args.current:
        paths = ['native/include','native/internal','native/src','tools/editor','config','bindings/java/src']
        changed = subprocess.check_output(['git','diff','--name-only',meta['base'],'--',*paths],cwd=root)
        assert not changed, changed.decode()
    print('Three retained diagnosis categories pass; no Ground case closed.')


if __name__ == '__main__':
    main()
