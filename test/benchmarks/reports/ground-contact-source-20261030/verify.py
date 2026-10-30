"""Replay current-pose terrain observation evidence without simulation/build."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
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
    for value in [b'terrain_contact_query_refusals=14 unavailable=1',
                  b'terrain_contact_floor_overlaps=24 speculative_no_overlap=48 surface_witnesses=39',
                  b'terrain_contact_sleeping_bodies=6 nonmutating_reads=48 source_replacements=6']:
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
    for name, expected in json.load(current.extractfile('owner/witnesses.json')).items():
        original = subprocess.check_output(['git', 'show', q['base'] + ':' + name], cwd=root)
        assert sha(original.replace(b'\r\n', b'\n')) == expected, name
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    records = json.load(current.extractfile('owner/results.json'))
    assert all(r['exit'] == 0 for r in records.values())
    observations = json.load(current.extractfile('owner/probe-observations.json'))
    for mode, recorded in enumerate(observations):
        raw = current.extractfile('owner/mode-' + str(mode) + '.log').read().decode()
        matches = re.findall(r'observe active=(\d) cache=(\d) cumulative=(\d+) z=(\S+) hits=(\d+)', raw)
        active, cache, total, z, hits = matches[-1]
        assert recorded == {'mode': mode, 'active': int(active), 'cache': int(cache),
                            'added_total': int(total), 'z': float(z), 'hits': int(hits)}
        if 1 <= mode <= 3:
            assert recorded['cache'] == 1 and recorded['hits'] == 0 and 'added depth=-' in raw
        elif mode == 4:
            assert recorded['active'] == recorded['cache'] == 0 and recorded['hits'] > 0
            assert 'sleep_tick=31' in raw
        else:
            assert recorded['cache'] == 1 and recorded['hits'] > 0
    rows = list(csv.reader(io.StringIO(current.extractfile('owner/outcomes.csv').read().decode())))
    assert [r[1:] for r in rows[1:]] == [['1','1','6','1'], ['1','1','0','1'], ['1','1','0','1'],
                                       ['1','1','0','1'], ['0','0','6','1']]
    receipt(current, 'owner/windows/', scopes)
    metrics(receipt(current, 'owner/windows-final/', {'lab-agent-body'}))
    receipt(current, 'owner/windows-ground/', {'lab-ground-physics'})
    with nested(current, 'owner/linux-evidence.tar.xz') as linux:
        receipt(linux, 'development/', scopes)
        first = json.load(linux.extractfile('results.json'))
        assert first['stages']['1-strict']['exit'] == first['stages']['1-cognitive']['exit'] == 0
        assert first['stages']['0-strict']['exit'] == 1
        review = linux.extractfile('0-strict.log').read()
        assert b'misc-include-cleaner' in review and b'readability-redundant-member-init' in review
        with nested(current, 'owner/linux-final-evidence.tar.xz') as final:
            metrics(receipt(final, 'development/', {'lab-agent-body'}))
            last = json.load(final.extractfile('results.json'))
            assert last['stages']['0-strict']['exit'] == last['stages']['0-cognitive']['exit'] == 0
            for result in [first, last]:
                assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
                assert result['raw_bytes'] < 67108864
        with nested(current, 'owner/linux-ground-evidence.tar.xz') as ground:
            receipt(ground, 'development/', {'lab-ground-physics'})
            stage = json.load(ground.extractfile('results.json'))
            assert stage['stages']['0-strict']['exit'] == stage['stages']['0-cognitive']['exit'] == 0
            assert stage['tools_before'] == stage['tools_after'] and stage['metadata_restored']
            assert stage['raw_bytes'] < 67108864
            for name in ground.getnames():
                if name.startswith('outputs/flat/'):
                    assert ground.extractfile(name).read() == linux.extractfile(name).read(), name
        parent = report.parent / 'ground-response-composition-20261029'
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
            original = json.load(old.extractfile('owner/replay.json'))
            replay = json.load(current.extractfile('owner/barrier.json'))
            assert replay['exit'] == 1 and replay['failures'] == original['failures']
            assert replay['parent_archive_sha256'] == pq['archive_sha256']
            assert len(replay['captures']) == len(replay['witnesses']) == 12
            for capture in replay['captures']:
                before = old.extractfile('owner/baseline/' + capture['name']).read()
                after = current.extractfile('owner/barrier/' + capture['name']).read()
                assert before == after and sha(after) == capture['sha256'] and len(after) == capture['bytes']
            text = current.extractfile('owner/barrier.log').read().decode()
            observed = re.findall(r'physical_terrain_witness status=(\d+) normal=(\S+) point=(\S+) penetration=(\S+)', text)
            assert [list(v) for v in observed] == replay['witnesses']
            assert sum(v[0] == '5' for v in observed) == 11 and sum(v[0] == '4' for v in observed) == 1
print('Verified cache/sleep counterexamples, 3 overlap-query categories, 6 direct contracts/OS and retained historical captures.')
