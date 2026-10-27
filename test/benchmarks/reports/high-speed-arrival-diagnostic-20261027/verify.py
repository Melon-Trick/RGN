"""Verify preserved failures and rejected prototype, not functional completion."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main(check_source):
    report = Path(__file__).resolve().parent
    q = json.loads((report / 'qualification.json').read_text())
    assert sha((report / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(report / 'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry['bytes'] and sha(data) == entry['sha256'], name

        def raw(name):
            return z.read('scratch/' + name)

        def obj(name):
            return json.loads(raw(name))

        def rows(name):
            return list(csv.DictReader(io.StringIO(raw(name).decode())))

        assert sha(raw('preserved-preview.cpp')) == '600e5543c75044967385d9bd0160c757267e13954466e112b5d697045d67bb0e'
        for host in ['windows', 'linux']:
            d = obj(host + '/result.json')
            assert d['runs'][0]['exit_code'] == 0 and d['runs'][1]['exit_code'] == 1
            assert not d['complete_wait_departure_and_arrival'] and d['budget_steps'] == 2048
            assert b'forecast=4 steps=2048' in raw(host + '/preview.stderr')
        matrices = ['matrix.csv', 'linux-matrix/matrix.stdout']
        for name in matrices:
            data = rows(name)
            assert len(data) == 18
            assert {(int(r['axis']), float(r['sign']), float(r['dt'])) for r in data} == {
                (a, sign, dt) for a in range(3) for sign in [-1, 1] for dt in [1/64, 1/32, 1/16]}
            for r in data:
                assert int(r['steps']) == 2048 and int(r['arrived']) == 0
                assert float(r['max_speed']) <= 8 and float(r['max_acceleration']) <= 16
                assert float(r['max_jerk']) <= 32 and int(r['region_exits']) >= 13
        assert obj('matrix-result.json')['exit_code'] == 0
        runs = obj('linux-matrix/result.json')['runs']
        assert all(r['exit_code'] == (1 if r['name'] == 'trace' else 0) for r in runs)
        assert obj('trace-result.json')['exit_code'] == 1
        assert len(rows('trace.csv')) == len(rows('linux-matrix/trace.stdout')) == 2048
        prototype = rows('gradient-matrix.stdout')
        assert len(prototype) == 18 and sum(int(r['arrived']) for r in prototype) == 6
        assert obj('gradient-result.json')['diagnostic_only']
        assert sha((report / 'arrival-oscillation.png').read_bytes()) == sha(raw('arrival-oscillation.png'))
        for name, digest in q['source_sha256'].items():
            assert sha(z.read('source/' + name)) == digest
            if check_source:
                assert sha((report.parents[3] / name).read_text(encoding='utf-8').encode()) == digest
    print('PASS: evidence verified; 0/18 arrivals per OS, prototype 6/18 excluded. Functional debt OPEN.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check-source', action='store_true')
    main(p.parse_args().check_source)
