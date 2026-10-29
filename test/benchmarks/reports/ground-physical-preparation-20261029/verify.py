"""Verify retained host journeys; does not execute navigation or qualify all modes."""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
p = Path(__file__).resolve().parent
q = json.loads((p / 'qualification.json').read_text())
packed = (p / 'evidence.tar.xz').read_bytes()
assert len(packed) == q['archive_bytes'] and hashlib.sha256(packed).hexdigest() == q['archive_sha256']
assert hashlib.sha256((p / q['reference_report']).read_bytes()).hexdigest() == q['reference_report_sha256']
def inspect(files, box):
    counts = dict(arrivals=0, roundtrips=0, holds=0, observations=0, refusals=0, timeouts=0)
    margins = []
    assert len(files) == 12
    for name, value in files:
        scale, turn, reverse, _ = Path(name).stem.split('-')
        scale, turn, reverse = float(scale), bool(int(turn)), bool(int(reverse))
        rows = list(csv.DictReader(io.StringIO(value.decode())))
        counts['observations'] += len(rows)
        legs = {row['leg'] for row in rows if row['state'] == '5'}
        counts['arrivals'] += len(legs)
        counts['roundtrips'] += len(legs) == 2
        counts['refusals'] += rows[-1]['state'] == '6'
        counts['timeouts'] += rows[-1]['state'] == '3'
        for leg in legs:
            arrived = [x for x in rows if x['leg'] == leg and x['state'] == '5']
            assert len(arrived) == 33
            final = arrived[-1]
            assert all(float(final[k]) == 0 for k in ['vx', 'vy', 'vz', 'ax', 'ay', 'az'])
            assert final['active'] == '0' and int(final['terrainContacts']) > 0
            side = (-4 if reverse else 4) * (1 if leg == '0' else -1) * scale
            goal = [0, side, 0] if turn else [side, 0, 0]
            assert math.dist([float(final['p' + axis]) for axis in 'xyz'], goal) <= .2 * scale
            counts['holds'] += 32
        if box:
            margins.extend(math.hypot(max(abs(float(x['px']))/scale-1, 0),
                                      max(abs(float(x['py']))/scale-1, 0)) - .25 for x in rows)
    if box:
        counts['minimum_normalized_capsule_box_clearance'] = min(margins)
    return counts

with tarfile.open(fileobj=io.BytesIO(packed)) as a:
    def data(name):
        return a.extractfile(name).read()
    manifest = json.loads(data('MANIFEST.json'))
    assert set(a.getnames()) == set(manifest) | {'MANIFEST.json'}
    for name, expected in manifest.items():
        value = data(name)
        assert len(value) == expected['bytes'] and hashlib.sha256(value).hexdigest() == expected['sha256'], name
    receipt = json.loads(data(q['windows_receipt']))
    assert receipt['passed'] and receipt['selected_tests'] == ['rgn.lab-ground-physics']
    for mode in ['0', '7', '8']:
        files = [(n, data(n)) for n in manifest if n.startswith('owner/windows-mode-' + mode + '/') and n.endswith('.csv')]
        assert inspect(files, True) == q['results']['windows'][mode]
    assert inspect([(n, data(n)) for n in manifest if n.startswith('windows/flat/') and n.endswith('.csv')], False) == q['results']['windows']['flat']
    with tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz'))) as linux:
        for name, expected in json.loads(linux.extractfile('MANIFEST.json').read()).items():
            value = linux.extractfile(name).read()
            assert len(value) == expected['bytes'] and hashlib.sha256(value).hexdigest() == expected['sha256']
        receipt = json.loads(linux.extractfile(q['linux_receipt']).read())
        assert receipt['passed'] and receipt['selected_tests'] == ['rgn.lab-ground-physics']
        log = linux.extractfile('mode-7.log').read().decode()
        assert 'status=6 fitting=3' in log and 'source_chord_refused=12 -> 13' in log
        results = json.loads(linux.extractfile('results.json').read())
        assert all(results['invalid-' + str(i)]['exit'] == 1 for i in range(4))
        for mode in ['0', '7', '8']:
            files = [(n, linux.extractfile(n).read()) for n in linux.getnames() if n.startswith('mode-' + mode + '/') and n.endswith('.csv')]
            assert inspect(files, True) == q['results']['linux'][mode]
        files = [(n, linux.extractfile(n).read()) for n in linux.getnames() if n.startswith('outputs/flat/') and n.endswith('.csv')]
        assert inspect(files, False) == q['results']['linux']['flat']
    results = json.loads(data('owner/windows-final-results.json'))
    assert all(results['mode-' + str(i)]['exit'] == 1 for i in [0, 7, 8])
    assert all(results['invalid-' + str(i)]['exit'] == 1 for i in range(4))
    assert all(x['exit'] == 0 for x in json.loads(data('owner/review.json')).values())
for platform in ['windows', 'linux']:
    values = q['results'][platform]
    assert values['flat']['arrivals'] == 24 and values['flat']['holds'] == 768
    assert values['0']['refusals'] == 7 and values['0']['timeouts'] == 5
    for mode in ['7', '8']:
        assert values[mode]['arrivals'] == 23 and values[mode]['roundtrips'] == 11
        assert values[mode]['holds'] == 736 and values[mode]['refusals'] == 1 and values[mode]['timeouts'] == 0
        assert values[mode]['minimum_normalized_capsule_box_clearance'] > 0
assert q['linear_csv_identity']
if args.check_source:
    root = p.parents[3]
    for name, expected in q['source_sha256_lf'].items():
        assert hashlib.sha256((root / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == expected, name
print('One targeted CTest per OS; two prepared modes each finish 11/12 roundtrips; remaining fitting refusal retained.')
