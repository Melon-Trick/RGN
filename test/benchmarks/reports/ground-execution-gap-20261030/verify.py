"""Verify retained Ground execution experiments without compiling or simulating."""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import re
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def number_fields(line):
    return {k: float(v) for k, v in (part.split('=', 1) for part in line.split()[1:])}


def analyze(read):
    """Read native output only; no inferred arrivals or missing-case successes."""
    result = {}
    for family, log_prefix, trace_prefix in [
        ('physical', 'mode-', 'mode-'), ('exact', 'exact-mode-', 'exact-')
    ]:
        modes = {}
        for mode in [0, 7, 8]:
            log = read(f'owner/{log_prefix}{mode}.log').decode()
            parts = log.split('ground_configuration ')[1:]
            assert len(parts) == 12
            cases = []
            for index, part in enumerate(parts):
                config = number_fields('config ' + part.splitlines()[0])
                assert config['smoothing'] == mode and config['maximum_steps'] == 2048
                label = f"{config['scale']:.6f}-{(index // 2) % 2}-{index % 2}-1.csv"
                summaries = re.findall(r'^execution_summary .*', part, re.M)
                assert len(summaries) == 1
                summary = number_fields(summaries[0])
                arrivals = re.findall(r'^ground_physics_arrival leg=(\d+)', part, re.M)
                assert arrivals in [[], ['0'], ['0', '1']]
                gaps = [dict(field.split('=', 1) for field in line.split()[1:])
                        for line in re.findall(r'^execution_gap .*', part, re.M)]
                lost = [gap for gap in gaps if gap['actual_outside'] == '1']
                if lost:
                    assert len(lost) == 1 and lost[0]['command_permitted'] == '1'
                    assert lost[0]['actual_chord_refused'] == '1'
                records = list(csv.DictReader(io.StringIO(read(f'owner/{trace_prefix}{mode}/{label}').decode())))
                assert records
                last = records[-1]
                previous = records[-65]
                travel = math.dist([float(last[k]) for k in ['px', 'py', 'pz']],
                                   [float(previous[k]) for k in ['px', 'py', 'pz']])
                initial_route = part.split('ground_plan leg=0', 1)[1].split('ground_plan leg=1', 1)[0]
                initial_points = re.findall(r'^ground_point=.*', initial_route, re.M)
                cases.append({'label': label, 'summary': summary, 'arrivals': len(arrivals),
                              'lost': lost, 'last': last, 'last_64_steps_displacement': travel,
                              'initial_points': initial_points})
            terminal = number_fields(log.splitlines()[-1])
            assert terminal['barrier_failures'] == sum(c['arrivals'] != 2 for c in cases)
            assert terminal['ground_physics_walks'] == 2 * sum(c['arrivals'] == 2 for c in cases)
            modes[str(mode)] = {'cases': cases, 'terminal': terminal}
        result[family] = modes
    for family, counts in [('physical', [12, 0, 0]), ('exact', [2, 0, 0])]:
        for mode, failures in zip([0, 7, 8], counts):
            assert result[family][str(mode)]['terminal']['barrier_failures'] == failures
    physical = result['physical']['0']['cases']
    assert sum(bool(c['lost']) for c in physical) == 7
    assert sum(c['summary']['escaped_support'] for c in physical) == 7
    assert sum(c['summary']['rejected_actual_chord'] for c in physical) == 7
    caps = [c for c in physical if not c['lost']]
    assert len(caps) == 5 and all(c['last_64_steps_displacement'] < .001 for c in caps)
    for case in caps:
        last = case['last']
        assert abs(float(last['px']) - float(last['tx'])) < .00001
        assert abs(float(last['py']) - float(last['ty'])) < .00001
        assert float(last['pz']) < float(last['tz'])
    exact_caps = [c for c in result['exact']['0']['cases'] if c['arrivals'] != 2]
    assert len(exact_caps) == 2 and all(c['last_64_steps_displacement'] > .45 for c in exact_caps)
    for mode in ['0', '7', '8']:
        for actual, control in zip(result['physical'][mode]['cases'], result['exact'][mode]['cases']):
            assert actual['label'] == control['label'] and actual['initial_points'] == control['initial_points']
            assert control['summary']['differing_velocity'] == control['summary']['differing_position'] == 0
            assert control['summary']['escaped_support'] == control['summary']['rejected_actual_chord'] == 0
            if mode != '0':
                assert actual['summary']['escaped_support'] == actual['summary']['rejected_actual_chord'] == 0
    full = read('owner/full-mode-0.log').decode()
    witnesses = re.findall(r'baked_surface_witness tick=(\d+) selected_outside=(\d+) complete_contains=(\d+) complete_actual_chord=(\d+)', full)
    assert len(witnesses) == 19
    losses = [row for row in witnesses if row[1] == '1']
    assert len(losses) == 7 and all(row[2:] == ('0', '0') for row in losses)
    for case in physical:
        assert read('owner/full-0/' + case['label']) == read('owner/mode-0/' + case['label'])
    result['full_surface_losses'] = [list(row) for row in losses]
    return result


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    q = json.loads((report / 'qualification.json').read_text())
    assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    assert sha((report / 'outcomes.png').read_bytes()) == q['visualization_sha256']
    with tarfile.open(report / 'evidence.tar.xz') as archive:
        read = lambda name: archive.extractfile(name).read()
        for name, expected in json.loads(read('MANIFEST.json')).items():
            data = read(name)
            assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
        assert analyze(read) == json.loads(read('owner/analysis.json'))
        for name, expected in q['sources_lf_sha256'].items():
            assert sha(read('source/' + name)) == expected
            if check_source:
                assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for file in ['results.json', 'exact-results.json', 'full-results.json']:
            records = json.loads(read('owner/' + file))
            assert records['compile']['exit'] == records['link']['exit'] == 0
            for name, result in records.items():
                assert result['exit'] == (1 if name == 'mode-0' else 0)
        receipt_names = [name for name in archive.getnames() if name.startswith('owner/development/') and name.endswith('/regression.json')]
        assert len(receipt_names) == 1
        receipt = json.loads(read(receipt_names[0]))
        assert receipt['passed'] and receipt['selection']['tests'] == ['lab-ground-physics']
        xml = ET.fromstring(read(receipt_names[0].rsplit('/', 1)[0] + '/tests.xml'))
        tests = xml.findall('.//testcase')
        assert len(tests) == 1 and tests[0].attrib['name'] == 'rgn.lab-ground-physics'
        assert tests[0].find('failure') is None and tests[0].find('skipped') is None
        parent = report.parent / 'ground-contact-source-20261030'
        pq = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as previous:
            for case in json.loads(read('owner/analysis.json'))['physical']['0']['cases']:
                label = case['label']
                assert read('owner/mode-0/' + label) == previous.extractfile('owner/barrier/' + label).read()
                flat = label[:-5] + '0.csv'
                cache_name = 'build/Windows/editor/test/lab/ground-physics-contracts/' + flat
                assert read('cache/' + cache_name) == previous.extractfile(pq['cache_files'][cache_name]['archive_name']).read()
    print('Verified Windows: 36 physical + 36 exact-control + 12 full-surface diagnostic cases; original 12 failures and 12 flat captures unchanged; one targeted CTest passed.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
