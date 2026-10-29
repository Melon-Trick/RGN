"""Replay retained actuation ownership and model evidence without rebuilding."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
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


def receipt(archive, prefix, expected):
    result = json.loads(one(archive, prefix, '/regression.json'))
    assert result['passed'] and all(s['passed'] for s in result['stages'])
    assert set(result['selection']['tests']) == expected
    tests = ET.fromstring(one(archive, prefix, '/tests.xml')).findall('.//testcase')
    assert {t.attrib['name'] for t in tests} == {'rgn.' + n for n in expected}
    assert all(t.find('failure') is None and t.find('skipped') is None for t in tests)
    return one(archive, prefix, '/tests.xml')


def metrics(output):
    for value in [b'actuation_owned_observations=3 transferred_owners=3',
                  b'actuation_free_steps=432 gravity_hold_mismatches=54 maximum_velocity_error=0',
                  b'actuation_contact_cases=18 free_model_mismatches=18']:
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


scopes = {'lab-agent-body', 'lab-update-observation', 'lab-physics-admission',
          'lab-ground-physics', 'lab-procedural-hills', 'jolt-runtime'}
with tarfile.open(report / 'evidence.tar.xz') as current:
    manifest(current)
    for name, expected in q['sources_lf_sha256'].items():
        assert sha(current.extractfile('source/' + name).read()) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, expected in q['cache_files'].items():
        data = current.extractfile(expected['archive_name']).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
    witnesses = json.load(current.extractfile('owner/contract-map.json'))['witness_source_sha256_lf']
    for name, expected in witnesses.items():
        original = subprocess.check_output(['git', 'show', q['base'] + ':' + name], cwd=root)
        assert sha(original.replace(b'\r\n', b'\n')) == expected, name
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    receipt(current, 'owner/windows/', scopes)
    metrics(receipt(current, 'owner/windows-final/', {'lab-agent-body'}))
    baseline = json.load(current.extractfile('owner/baseline.json'))
    replay = json.load(current.extractfile('owner/replay.json'))
    assert baseline['exit'] == replay['exit'] == 1 and baseline['head'] == q['base']
    failures = lambda data: [s for s in data.decode().splitlines() if s.startswith(('barrier_case=', 'sleep_permission'))]
    before_failures = failures(current.extractfile('owner/baseline.log').read())
    assert before_failures == failures(current.extractfile('owner/after.log').read()) == replay['failures']
    assert sum('journey refused:' in s for s in before_failures) == 7
    assert sum('before the fixture limit' in s for s in before_failures) == 5
    assert 'ground_physics_walks=0 barrier_failures=12' in before_failures[-1]
    assert len(replay['captures']) == 12
    residuals = json.load(current.extractfile('owner/residuals.json'))['cases']
    f32 = lambda x: struct.unpack('f', struct.pack('f', x))[0]
    for capture, recorded in zip(replay['captures'], residuals, strict=True):
        name = capture['name']
        before = current.extractfile('owner/baseline/' + name).read()
        after = current.extractfile('owner/after/' + name).read()
        assert before == after and sha(before) == capture['sha256'] and len(before) == capture['bytes']
        rows = list(csv.DictReader(io.StringIO(before.decode())))
        pairs = list(zip(rows, rows[1:]))
        velocity = {a: max(abs(f32(float(y['v'+a]))-f32(float(x['d'+a]))) for x, y in pairs) for a in 'xyz'}
        position = {a: max(abs(f32(float(y['p'+a]))-f32(f32(float(x['p'+a]))+f32(f32(float(x['d'+a]))/64)))
                           for x, y in pairs) for a in 'xyz'}
        assert recorded == {'case': name, 'observations': len(rows), 'max_velocity_residual': velocity,
                            'max_position_residual': position, 'last': rows[-1]}
    visual_rows = list(csv.reader(io.StringIO(current.extractfile('owner/outcomes.csv').read().decode())))
    assert [row[1:] for row in visual_rows[1:]] == [['3', '3'], ['432', '432'], ['54', '54'], ['0', '0'], ['18', '18']]
    with nested(current, 'owner/linux-evidence.tar.xz') as linux:
        receipt(linux, 'development/', scopes)
        first = json.load(linux.extractfile('results.json'))
        assert first['stages']['0-strict']['exit'] == first['stages']['0-cognitive']['exit'] == 0
        assert first['stages']['1-strict']['exit'] == 1
        assert b'bugprone-use-after-move' in linux.extractfile('1-strict.log').read()
        with nested(current, 'owner/linux-final-evidence.tar.xz') as final:
            metrics(receipt(final, 'development/', {'lab-agent-body'}))
            last = json.load(final.extractfile('results.json'))
            assert last['stages']['0-strict']['exit'] == last['stages']['0-cognitive']['exit'] == 0
            for result in [first, last]:
                assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
                assert result['raw_bytes'] < 67108864
        parent = report.parent / 'lab-shape-admission-20261029'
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
print('Verified actuation ownership, 432 free steps/18 contact counterexamples per OS, 6 direct contracts and unchanged original failures/captures.')
