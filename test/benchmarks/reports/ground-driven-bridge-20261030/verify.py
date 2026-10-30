import csv
import io
import json
import math
import re


def fields(line):
    return dict(token.split('=', 1) for token in line.split()[1:])


def analyze(read):
    controls = [fields(line) for line in read('owner/contracts.log').decode().splitlines()
                if line.startswith('control_case ')]
    assert len(controls) == 54
    assert len({(c['scale'],c['axis'],c['sign'],c['cap']) for c in controls}) == 54
    assert all(float(c['mapped_error']) <= float(c['tolerance']) for c in controls)
    assert all(int(c['model_steps']) <= 641 for c in controls)
    counterexamples = sum(float(c['double_servo_error']) > float(c['tolerance']) for c in controls)
    assert counterexamples == 30
    assert 'control_summary cases=54 double_servo_counterexamples=30' in read('owner/contracts.log').decode()
    result = {'controls': {'cases':54, 'counterexamples':counterexamples,
                           'maximum_mapped_velocity_error':max(float(c['mapped_error']) for c in controls),
                           'maximum_double_servo_error':max(float(c['double_servo_error']) for c in controls)},
              'modes':{}}
    for mode in [0,7,8]:
        text = read(f'owner/driven-{mode}.log').decode()
        parts = text.split('ground_configuration ')[1:]
        assert len(parts) == 12
        cases = []
        for index, part in enumerate(parts):
            config = fields('config ' + part.splitlines()[0])
            assert int(config['maximum_steps']) == 2048 and int(config['smoothing']) == mode
            label = f"{float(config['scale']):.6f}-{(index // 2) % 2}-{index % 2}-1.csv"
            rows = list(csv.DictReader(io.StringIO(read(f'owner/driven-{mode}/{label}').decode())))
            summaries = re.findall(r'^driven_summary .*', part, re.M)
            assert len(summaries) == 1
            summary = fields(summaries[0])
            attempts = [fields(line) for line in re.findall(r'^driven_attempt .*', part, re.M)]
            gaps = [fields(line) for line in re.findall(r'^driven_response_gap .*', part, re.M)]
            assert int(summary['escaped']) == 0
            assert len(gaps) == int(summary['divergent'])
            assert all(gap['terrain_query'] == '4' for gap in gaps)
            assert not re.findall(r'^ground_physics_arrival ', part, re.M)
            assert int(summary['physical_steps']) == len(rows) - int(attempts[-1]['valid'] == '0')
            reason = {'4':'commandRejected','5':'supportRejected'}[attempts[-1]['status']] if attempts[-1]['valid'] == '0' else 'stepCap'
            if reason == 'stepCap':
                assert len(rows) == 2048
            request = [float(v) for v in summary['request'].split(',')]
            last = rows[-1]
            cases.append({'label':label,'reason':reason,'summary':summary,'gaps':gaps,
                          'last':last,'terminal_request_speed':math.hypot(*request),
                          'last_64_step_displacement':math.dist([float(last[k]) for k in ['px','py','pz']],
                              [float(rows[max(0,len(rows)-65)][k]) for k in ['px','py','pz']])})
        total = {reason:sum(c['reason'] == reason for c in cases) for reason in ['commandRejected','supportRejected','stepCap']}
        total.update({'escaped':0,'arrivals':0,'divergent_steps':sum(int(c['summary']['divergent']) for c in cases),
                      'physical_steps':sum(int(c['summary']['physical_steps']) for c in cases),
                      'model_steps':sum(int(c['summary']['model_steps']) for c in cases)})
        assert f'sleep_permission_refusals=2 ground_physics_walks=0 barrier_failures=12' in text
        result['modes'][str(mode)] = {'cases':cases,'total':total}
    assert result['modes']['0']['total']['supportRejected'] == 8
    assert result['modes']['0']['total']['commandRejected'] == 1
    assert result['modes']['0']['total']['stepCap'] == 3
    assert sum(m['total']['divergent_steps'] for m in result['modes'].values()) == 8
    return result




def verify(check_source=False):
    import argparse
    import hashlib
    from pathlib import Path
    import tarfile
    import xml.etree.ElementTree as ET
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    sha = lambda data: hashlib.sha256(data).hexdigest()
    qualification = json.loads((report / 'qualification.json').read_text())
    packed = report / 'evidence.tar.xz'
    assert packed.stat().st_size == qualification['archive_bytes']
    assert sha(packed.read_bytes()) == qualification['archive_sha256']
    with tarfile.open(packed) as archive:
        read = lambda name: archive.extractfile(name).read()
        manifest = json.loads(read('MANIFEST.json'))
        for name, expected in manifest.items():
            value = read(name)
            assert len(value) == expected['bytes'] and sha(value) == expected['sha256'], name
        measured = analyze(read)
        assert measured == json.loads(read('owner/analysis.json'))
        render = json.loads(read('owner/render-receipt.json'))
        assert render['returncode'] == 0
        assert (report / 'outcomes.png').stat().st_size == render['bytes']
        assert sha((report / 'outcomes.png').read_bytes()) == render['sha256']
        original = json.loads(read('owner/initial-cohort/trace-hashes.json'))
        assert len(original) == 36
        for name, expected in original.items():
            assert sha(read('owner/' + name)) == expected, name
        assert json.loads(read('owner/driven-receipts.json')) == [
            {'mode':mode,'returncode':1} for mode in [0,7,8]]
        contracts = json.loads(read('owner/contracts-receipts.json'))
        assert [s['stage'] for s in contracts] == ['compile','link','run']
        assert all(s['returncode'] == 0 for s in contracts)
        assert read('owner/prepare.log').decode().splitlines()[:2] == ['compile 0','link 0']
        assert json.loads(read('owner/baseline-receipt.json'))['metadata_restored']
        receipts = [name for name in manifest if name.startswith('owner/development/') and name.endswith('/regression.json')]
        assert len(receipts) == 1
        receipt = json.loads(read(receipts[0]))
        assert receipt['passed'] and receipt['selection']['tests'] == ['lab-ground-physics']
        xml = ET.fromstring(read(receipts[0].rsplit('/',1)[0] + '/tests.xml'))
        tests = xml.findall('.//testcase')
        assert len(tests) == 1 and tests[0].attrib['name'] == 'rgn.lab-ground-physics'
        assert tests[0].find('failure') is None and tests[0].find('skipped') is None
        assert 'ground_physics_walks=24 barrier_failures=0' in read('owner/baseline-last-test.log').decode()
        for name, expected in qualification['sources_lf_sha256'].items():
            assert sha(read('source/' + name)) == expected
            if check_source:
                assert sha((root / name).read_bytes().replace(b'\r\n',b'\n')) == expected, name
        parent = report.parent / 'ground-execution-gap-20261030'
        pq = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as previous:
            for case in measured['modes']['0']['cases']:
                flat = case['label'][:-5] + '0.csv'
                name = 'build/Windows/editor/test/lab/ground-physics-contracts/' + flat
                assert read('owner/baseline-outputs/' + flat) == previous.extractfile(pq['cache_files'][name]['archive_name']).read()
    print('Verified Windows:54 isolated actuator cases,30 double-servo counterexamples;36 composed incomplete journeys,8 response differences,0 support escapes;one historical Ground CTest and12 unchanged flat captures. No production change/global qualification.')


if __name__ == '__main__':
    import argparse
    parser=argparse.ArgumentParser(__doc__)
    parser.add_argument('--check-source',action='store_true')
    verify(parser.parse_args().check_source)
