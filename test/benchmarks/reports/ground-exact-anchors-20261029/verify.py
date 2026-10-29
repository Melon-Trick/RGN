"""Verify retained evidence only; no navigation/build or global qualification."""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import tarfile


def digest(value):
    return hashlib.sha256(value).hexdigest()


def inspect(files, box):
    result = dict(arrivals=0, roundtrips=0, holds=0, observations=0, refusals=0, timeouts=0)
    margins = []
    assert len(files) == 12
    for name, value in files:
        scale, turn, reverse, _ = Path(name).stem.split('-')
        scale, turn, reverse = float(scale), bool(int(turn)), bool(int(reverse))
        rows = list(csv.DictReader(io.StringIO(value.decode())))
        result['observations'] += len(rows)
        legs = {x['leg'] for x in rows if x['state'] == '5'}
        result['arrivals'] += len(legs)
        result['roundtrips'] += len(legs) == 2
        result['refusals'] += rows[-1]['state'] == '6'
        result['timeouts'] += rows[-1]['state'] == '3'
        for leg in legs:
            arrived = [x for x in rows if x['leg'] == leg and x['state'] == '5']
            assert len(arrived) == 33
            final = arrived[-1]
            assert all(float(final[k]) == 0 for k in ['vx', 'vy', 'vz', 'ax', 'ay', 'az'])
            assert final['active'] == '0' and int(final['terrainContacts']) > 0
            side = (-4 if reverse else 4) * (1 if leg == '0' else -1) * scale
            goal = [0, side, 0] if turn else [side, 0, 0]
            assert math.dist([float(final['p' + axis]) for axis in 'xyz'], goal) <= .2 * scale
            result['holds'] += 32
        if box:
            margins.extend(math.hypot(max(abs(float(x['px'])) / scale - 1, 0),
                                      max(abs(float(x['py'])) / scale - 1, 0)) - .25 for x in rows)
    if box:
        result['minimum_normalized_capsule_box_clearance'] = min(margins)
    return result


def check_manifest(archive):
    manifest = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
    for name, expected in manifest.items():
        value = archive.extractfile(name).read()
        assert len(value) == expected['bytes'] and digest(value) == expected['sha256'], name
    return manifest


def verify(folder, check_source=False):
    q = json.loads((folder / 'qualification.json').read_text())
    packed = (folder / 'evidence.tar.xz').read_bytes()
    assert len(packed) == q['archive_bytes'] and digest(packed) == q['archive_sha256']
    for name, sha in q['reference_archive_sha256'].items():
        assert digest((folder / name).read_bytes()) == sha
    with tarfile.open(fileobj=io.BytesIO(packed)) as a:
        manifest = check_manifest(a)
        data = lambda n: a.extractfile(n).read()
        for platform in ['windows', 'linux']:
            if platform == 'linux':
                nested = tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz')))
                names = check_manifest(nested)
                read = lambda n: nested.extractfile(n).read()
                prefix, flat = 'mode-', 'outputs/flat/'
            else:
                nested = None
                names, read, prefix, flat = manifest, data, 'owner/windows-mode-', 'windows/flat/'
            for mode in ['0', '7', '8']:
                files = [(n, read(n)) for n in names if n.startswith(prefix + mode + '/') and n.endswith('.csv')]
                assert inspect(files, True) == q['results'][platform][mode]
            files = [(n, read(n)) for n in names if n.startswith(flat) and n.endswith('.csv')]
            assert inspect(files, False) == q['results'][platform]['flat']
            receipt = json.loads(read(q[platform + '_receipt']))
            assert receipt['passed'] and sorted(receipt['selected_tests']) == q['selected_tests']
            log = read('LastTest.log' if nested else 'owner/windows-final-LastTest.log').decode()
            assert 'near_endpoint_variants=36 guarded_queries=1296' in log
            assert 'guarded straight-path replays: 912' in log and '12 exact routes, 24 genuine refusals' in log
            for mode in ['7', '8']:
                log = read(('' if nested else 'owner/windows-') + 'mode-' + mode + '.log').decode()
                assert 'source_chord_refused' not in log and 'status=6' not in log
            if nested:
                memory = read('memory-near-anchors.log').decode()
                assert 'ERROR SUMMARY: 0 errors' in memory and 'in use at exit: 0 bytes' in memory
                nested.close()
        for name in ['reference-build.tar.xz', 'paired-ground.tar.xz']:
            with tarfile.open(fileobj=io.BytesIO(data('owner/' + name))) as nested:
                check_manifest(nested)
        review = json.loads(data('owner/review-comparison.json'))
        assert review['baseline'] == review['final']
        assert review['changed_functions_have_no_cognitive_findings'] and not review['whole_units_clean']
        strict = json.loads(data('owner/final-review.json'))
        assert all(v['exit'] == 0 for k, v in strict.items() if k.endswith('-strict'))
        red = json.loads(data(q['red_receipt']))
        assert not red['passed'] and any(not s['passed'] and s['name'] == 'tests' for s in red['stages'])
        bench = json.loads(data('owner/paired-ground-results.json'))
        assert bench['passed'] and bench['benchmarks']['ground-navigation']['timing']['passed']
        recast = json.loads(data('owner/recast-comparison.json'))
        assert recast['before_arrivals'] == recast['after_arrivals'] == 24
        assert len(recast['cases']) == 32
        assert not any(recast[k] for k in ['lost', 'recovered', 'changed_routes', 'changed_steps'])
        # Decode only one pair at a time: no retained full-report pair dump.
        with tarfile.open(folder / '../ground-rounded-step-20261029/evidence.tar.xz') as old:
            for case in recast['cases']:
                name = case['case']
                before = json.loads(old.extractfile('windows/recast/' + name).read())
                after = json.loads(data('windows/recast/' + name))
                assert before['scene'] == after['scene']
                assert before['navigation'] == after['navigation'] == case['after']
                assert before['steps'] == after['steps'] == case['steps_after']
                assert len(before['agents']) == len(after['agents'])
                for left, right in zip(before['agents'], after['agents']):
                    assert left['route'] == right['route']
                del before, after
        for platform in ['windows', 'linux']:
            r = q['results'][platform]
            assert r['flat']['arrivals'] == 24 and r['flat']['holds'] == 768
            assert r['0']['refusals'] == 7 and r['0']['timeouts'] == 5
            for mode in ['7', '8']:
                assert r[mode]['arrivals'] == 24 and r[mode]['roundtrips'] == 12
                assert r[mode]['holds'] == 768 and r[mode]['refusals'] == r[mode]['timeouts'] == 0
                assert r[mode]['minimum_normalized_capsule_box_clearance'] > 0
        assert data('owner/source-before-final.json') == data('owner/source-after-final.json')
        # Recompute identity of the unchanged physical linear witness, one CSV at a time.
        with tarfile.open(folder / '../ground-physical-preparation-20261029/evidence.tar.xz') as old:
            for name in manifest:
                if name.startswith('owner/windows-mode-0/') and name.endswith('.csv'):
                    assert old.extractfile(name).read() == data(name)
    if check_source:
        for name, sha in q['source_sha256_lf'].items():
            assert digest((folder.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == sha, name
    print('Six direct tests/OS; 1296 guarded near-anchor queries; both prepared modes 12/12 roundtrips/OS; linear refusals retained.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
