"""Verify the retained scope, including red fixtures and unresolved native replays."""
import hashlib
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / 'tools/editor'))
from compare_crowd_progress import compare_reports


def successful_cases(archive, name):
    cases = ET.fromstring(archive.read(name)).findall('.//testcase')
    return {case.attrib['name'] for case in cases
            if not any(case.find(tag) is not None for tag in ('failure', 'error', 'skipped'))}


def verify(folder):
    proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
    path = folder / proof['archive']['file']
    assert path.stat().st_size == proof['archive']['bytes']
    assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
    policy_text = (folder / 'development-policy.json').read_text(encoding='utf-8')
    assert hashlib.sha256(policy_text.encode('utf-8')).hexdigest() == proof['public_policy_text_sha256']
    assert hashlib.sha256((folder / 'progress.png').read_bytes()).hexdigest() == proof['image_sha256']
    with ZipFile(path) as archive:
        expected = {row['name']: row for row in proof['manifest']}
        assert len(expected) == len(proof['manifest']) == len(archive.namelist())
        assert set(archive.namelist()) == set(expected)
        for name, row in expected.items():
            data = archive.read(name)
            assert len(data) == row['bytes']
            assert hashlib.sha256(data).hexdigest() == row['sha256']
        receipts = proof['receipts']
        initial = json.loads(archive.read(receipts['windows_initial']))
        repaired = json.loads(archive.read(receipts['windows_repaired']))
        parity = json.loads(archive.read(receipts['windows_parity']))
        linux = json.loads(archive.read(receipts['linux']))
        assert not initial['passed'] and repaired['passed'] and parity['passed'] and linux['passed']
        windows_cases = successful_cases(archive, receipts['windows_initial'].replace('regression.json', 'tests.xml'))
        assert len(windows_cases) == 46
        windows_cases |= successful_cases(archive, receipts['windows_repaired'].replace('regression.json', 'tests.xml'))
        windows_cases |= successful_cases(archive, receipts['windows_parity'].replace('regression.json', 'tests.xml'))
        linux_cases = successful_cases(archive, receipts['linux'].replace('regression.json', 'tests.xml'))
        assert len(windows_cases) == len(linux_cases) == 47 and windows_cases == linux_cases
        assert initial['policy_sha256'] == linux['policy_sha256'] == proof['policy_sha256']
        executed_policy = archive.read('policies/qualified-policy.json')
        assert hashlib.sha256(executed_policy).hexdigest() == proof['policy_sha256']
        assert json.loads(policy_text) == json.loads(executed_policy)
        four_ports = json.loads(archive.read('four-ports-projected.json'))
        assert four_ports['passed'] and four_ports['bitwise_equal'] and four_ports['rows_per_port'] == 72
        assert len(four_ports['ports']) == 4
        for platform in ('windows', 'linux'):
            c = json.loads(archive.read('parity-comparison-' + platform + '/qualification.json'))
            assert c['passed'] and c['bitwise_equal'] and c['c_rows'] == c['java_rows'] == 288
            assert set(c['families'].values()) == {72} and len(c['families']) == 4
            campaign = json.loads(archive.read('replays/' + platform + '/candidate/qualification.json'))
            assert campaign['passed'] and len(campaign['cases']) == 6
            for row in campaign['cases']:
                name = row['case']
                before = json.loads(archive.read('replays/' + platform + '/reference/' + name + '/report.json'))
                after = json.loads(archive.read('replays/' + platform + '/candidate/' + name + '/report.json'))
                compared = compare_reports(before, after)
                assert compared == row['comparison'] and compared['passed']
                assert not compared['lost_arrivals'] and not compared['lost_terminals']
                assert row['safety']['safety_passed'] and not row['safety']['errors'] and not row['new_failures']
                assert before['navigation'] == after['navigation'] == 'failed'
                scene = archive.read('replays/' + platform + '/candidate/' + name + '/scene.json')
                assert scene == archive.read('replays/' + platform + '/reference/' + name + '/scene.json')
        memory = archive.read('math-memory/valgrind.log').decode()
        assert '2 allocs, 2 frees' in memory and 'in use at exit: 0 bytes in 0 blocks' in memory
        assert 'ERROR SUMMARY: 0 errors' in memory
        assert 'primitives=30000 certificates=27978' in archive.read('math-memory/execute.stdout.log').decode()
        assert json.loads(archive.read('strict-math/qualification.json'))['exit'] == 0
        owners = json.loads(archive.read('strict-domain/qualification.json'))['rows']
        assert len(owners) == 2 and all(row['exit'] == 0 for row in owners)
        benchmarks = json.loads(archive.read('benchmark-recovered/qualification.json'))
        old = json.loads(archive.read('benchmark-reference/qualification.json'))
        assert benchmarks['passed'] and len(benchmarks['rows']) == 21
        assert all(row['identical'] for row in benchmarks['rows'])
        assert benchmarks['reference_archive_sha256'] == old['reference_archive_sha256']
        absolute = json.loads(archive.read('benchmark-absolute/regression.json'))
        assert absolute['contracts_total'] == len(absolute['stages']) == 21
        assert absolute['contracts_passed'] == sum(s['passed'] for s in absolute['stages'])
        assert absolute['passed'] and absolute['contracts_passed'] == 21
        rejected_profile = json.loads(archive.read('sdk-profile-lost/qualification.json'))
        assert not rejected_profile['passed'] and len(rejected_profile['lost_events']) == 5
        assert rejected_profile['native_behavior_identical_except_wall_times']
        refused_buffer = json.loads(archive.read('sdk-profile-buffer-refused/qualification.json'))
        assert not refused_buffer['passed'] and refused_buffer['stages'][0]['exit'] == 255
        profile = json.loads(archive.read('sdk-profile/qualification.json'))
        assert ((folder / 'flamegraph.svg').read_text(encoding='utf-8')
                == archive.read('sdk-profile/flamegraph.svg').decode('utf-8').replace('\r\n', '\n'))
        assert profile['native_behavior_identical_except_wall_times']
        assert profile['passed'] and profile['unknown_percent'] == 0 and not profile['lost_events']
        assert proof['public_abi_configuration_unchanged'] and not proof['large_ground_delivery_qualified']
    print('Verified: 47 contracts per platform, 288 C/Java rows per platform, 12 safe replays; Ground remains open')


if __name__ == '__main__':
    verify(Path(__file__).resolve().parent)
