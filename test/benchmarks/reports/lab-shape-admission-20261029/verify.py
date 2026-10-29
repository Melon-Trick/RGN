"""Replay retained body-bounds admission evidence without a build or simulation."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
root = report.parents[3]
q = json.loads((report / 'qualification.json').read_text())
sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
assert sha((report / 'outcomes.png').read_bytes()) == q['visualization_sha256']


def manifest(archive):
    for name, expected in json.load(archive.extractfile('MANIFEST.json')).items():
        data = archive.extractfile(name).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name


def nested(archive, name):
    child = tarfile.open(fileobj=io.BytesIO(archive.extractfile(name).read()))
    manifest(child)
    return child


def one(archive, prefix, suffix):
    names = [n for n in archive.getnames() if n.startswith(prefix) and n.endswith(suffix)]
    assert len(names) == 1, names
    return archive.extractfile(names[0]).read()


def receipt(archive, prefix):
    result = json.loads(one(archive, prefix, '/regression.json'))
    assert result['passed'] and all(s['passed'] for s in result['stages'])
    expected = {'lab-agent-body', 'lab-update-observation', 'lab-physics-admission',
                'lab-ground-physics', 'lab-procedural-hills', 'jolt-runtime'}
    assert set(result['selection']['tests']) == expected
    tests = ET.fromstring(one(archive, prefix, '/tests.xml')).findall('.//testcase')
    assert {t.attrib['name'] for t in tests} == {'rgn.' + n for n in expected}
    assert all(t.find('failure') is None and t.find('skipped') is None for t in tests)
    output = one(archive, prefix, '/tests.xml')
    for value in [b'physics_bounds_initial_refusals=25',
                  b'physics_bounds_replacement_refusals=150 preserved_steps=96',
                  b'physics_bounds_obstacle_refusals=4 resumed_steps=4']:
        assert value in output, value


def compare(before, after, name):
    if name.endswith('/summary.json'):
        a, b = json.loads(before), json.loads(after)
        for field in ['initial_query_milliseconds', 'wall_clock_milliseconds']:
            del a['metrics'][field]
            del b['metrics'][field]
        assert a == b, name
    else:
        assert before == after, name


with tarfile.open(report / 'evidence.tar.xz') as current:
    manifest(current)
    assert not json.loads(one(current, 'owner/red/', '/regression.json'))['passed']
    assert b'invalid local/translated Jolt bounds refuse' in one(current, 'owner/red/', '/tests.log')
    for name, expected in q['sources_lf_sha256'].items():
        assert sha(current.extractfile('source/' + name).read()) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, expected in q['cache_files'].items():
        data = current.extractfile(expected['archive_name']).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
    after = json.load(current.extractfile('owner/probe-after.json'))
    for mode in [1, 6]:
        original = current.extractfile('owner/mode-' + str(mode) + '.log').read()
        assert b'admitted=1' in original and b'step=0 finite=0 phase=1 failure=7' in original
    for mode in range(1, 6):
        assert after[str(mode)]['exit'] == 0 and 'admitted=0' in after[str(mode)]['stdout']
        assert 'step=' not in after[str(mode)]['stdout']
    assert 'step=0 finite=1 phase=0 failure=8' in after['6']['stdout']
    assert 'step=1 finite=1 phase=1 failure=0' in after['0']['stdout']
    rows = list(csv.reader(io.StringIO(current.extractfile('owner/outcomes.csv').read().decode())))
    assert rows[1] == ['Ordinary', '1', '1', '1', 'Finite update']
    assert rows[2] == ['Capsule sum', '1', '0', '0', 'No update']
    assert rows[7] == ['Moving target', '1', '0', '1', 'No update']
    assert all(row[1:] == ['1', '1', '0', 'No update'] for row in rows[3:7])
    receipt(current, 'owner/windows/')
    with nested(current, 'owner/linux-evidence.tar.xz') as linux:
        receipt(linux, 'development/')
        result = json.load(linux.extractfile('results.json'))
        assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
        assert result['raw_bytes'] < 67108864
        assert all(result['stages'][str(i) + '-' + mode]['exit'] == 0
                   for i in range(2) for mode in ['strict', 'cognitive'])
        parent = report.parent / 'lab-mass-admission-20261029'
        pq = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as old:
            with nested(old, 'owner/linux-evidence.tar.xz') as old_linux:
                windows_count = linux_count = 0
                for name, expected in q['cache_files'].items():
                    if '/physics-admission-contracts/' in name:
                        continue
                    prior = pq['cache_files'][name]
                    before = old.extractfile(prior['archive_name']).read()
                    assert len(before) == prior['bytes'] and sha(before) == prior['sha256']
                    compare(before, current.extractfile(expected['archive_name']).read(), name)
                    windows_count += 1
                for name in linux.getnames():
                    if name.startswith('outputs/flat/') or name.startswith('outputs/artifacts/procedural_hills/'):
                        compare(old_linux.extractfile(name).read(), linux.extractfile(name).read(), name)
                        linux_count += 1
                assert windows_count == linux_count == 17
print('Verified: private bounds admission, typed obstacle refusal, 3 categories, 6 direct contracts/OS, 17 captures/OS and 4 focused reviews.')
