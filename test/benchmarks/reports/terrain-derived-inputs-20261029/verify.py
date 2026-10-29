"""Verify targeted numeric-boundary evidence without rebuilding."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
root = report.parents[3]
q = json.loads((report / 'qualification.json').read_text())
sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
assert sha((report / 'certificate.png').read_bytes()) == q['visualization_sha256']

def manifest(t):
    for name, expected in json.load(t.extractfile('MANIFEST.json')).items():
        b = t.extractfile(name).read()
        assert len(b) == expected['bytes'] and sha(b) == expected['sha256'], name

def receipt(t, prefix, count):
    names = [n for n in t.getnames() if n.startswith(prefix) and n.endswith('/regression.json')]
    assert len(names) == 1, names
    r = json.load(t.extractfile(names[0]))
    assert r['passed'] and all(s['passed'] for s in r['stages'])
    assert len(r['selection']['tests']) == count
    assert not r['selection']['java']
    return r

def cache_data(outer, linux, value):
    if 'archive_name' in value:
        return outer.extractfile(value['archive_name']).read()
    a = value['alias']
    b = linux.extractfile(a['member']).read().replace(b'\r\n', b'\n')
    return b.replace(b'\n', b'\r\n') if a['newline'] == 'crlf' else b

def compare(before, after, case):
    assert sha(before) == case['parent_sha256'] and sha(after) == case['current_sha256']
    if case['path'].endswith('/summary.json'):
        a, b = json.loads(before), json.loads(after)
        for key in ['initial_query_milliseconds', 'wall_clock_milliseconds']:
            del a['metrics'][key]
            del b['metrics'][key]
        assert a == b
    else:
        assert before == after

with tarfile.open(report / 'evidence.tar.xz') as t:
    manifest(t)
    nested = {}
    for n in ['linux-evidence.tar.xz', 'linux-before-extraction-evidence.tar.xz',
              'ubsan-before.tar.xz', 'ubsan-after.tar.xz', 'certificate-evidence.tar.xz']:
        nested[n] = tarfile.open(fileobj=io.BytesIO(t.extractfile('owner/' + n).read()))
        manifest(nested[n])
    receipt(t, 'owner/windows/', 8)
    receipt(t, 'owner/windows-final/', 4)
    assert receipt(t, 'owner/scopes/', 0)['python_tests'] == ['test_development_scopes.py']
    final, initial = nested['linux-evidence.tar.xz'], nested['linux-before-extraction-evidence.tar.xz']
    receipt(initial, 'development/', 8)
    receipt(final, 'development/', 4)
    f, i = json.load(final.extractfile('results.json')), json.load(initial.extractfile('results.json'))
    assert f['tools_before'] == f['tools_after'] == i['tools_before'] == i['tools_after']
    assert f['metadata_restored'] and i['metadata_restored']
    assert f['raw_bytes'] < 67108864 and i['raw_bytes'] < 67108864
    assert f['stages']['0-strict']['exit'] == f['stages']['0-cognitive']['exit'] == 0
    assert i['stages']['0-cognitive']['exit'] == 1
    for index in range(1, 5):
        assert i['stages'][str(index) + '-strict']['exit'] == i['stages'][str(index) + '-cognitive']['exit'] == 0
    before, after = nested['ubsan-before.tar.xz'], nested['ubsan-after.tar.xz']
    b, a = json.load(before.extractfile('results.json')), json.load(after.extractfile('results.json'))
    for name in ['frequency', 'extent', 'query']:
        assert b['stages'][name]['exit'] == 1 and a['stages'][name]['exit'] == 0
        assert b'runtime error:' in before.extractfile(name + '.log').read()
    assert b'terrain_valid=1 nonfinite_triangles=10' in before.extractfile('box.log').read()
    assert b'terrain_valid=0 nonfinite_triangles=0' in after.extractfile('box.log').read()
    for name in ['ordinary', 'frequency', 'extent', 'query', 'box']:
        assert a['stages'][name]['exit'] == 0
        assert b'runtime error:' not in after.extractfile(name + '.log').read()
    cost = nested['certificate-evidence.tar.xz']
    old = re.findall(rb'boxes=(\d+) queries=128 checks=(\d+) sum=0', cost.extractfile('original.log').read())
    new = re.findall(rb'boxes=(\d+) queries=128 checks=(\d+) sum=0', cost.extractfile('final.log').read())
    assert old == [(b'1', b'256'), (b'16', b'4096'), (b'128', b'32768')]
    assert new == [(b'1', b'0'), (b'16', b'0'), (b'128', b'0')]
    for name, expected in q['source_sha256_lf'].items():
        assert sha(t.extractfile('owner/source/' + name).read()) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, value in q['cache_files'].items():
        data = cache_data(t, final, value)
        assert len(data) == value['bytes'] and sha(data) == value['sha256'], name
    parent = report.parent / 'lab-owned-inputs-20261029'
    pq = json.loads((parent / 'qualification.json').read_text())
    assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
    with tarfile.open(parent / 'evidence.tar.xz') as pt:
        with tarfile.open(fileobj=io.BytesIO(pt.extractfile('owner/linux-evidence.tar.xz').read())) as pl:
            for case in json.load(t.extractfile('owner/parent-comparison.json'))['captures']:
                name = case['path']
                compare(cache_data(pt, pl, pq['cache_files'][name]), cache_data(t, final, q['cache_files'][name]), case)
            for case in json.load(t.extractfile('owner/linux-parent-comparison.json'))['captures']:
                name = case['path']
                compare(pl.extractfile(name).read(), final.extractfile(name).read(), case)
    fingerprint = json.load(t.extractfile('owner/box-fingerprint.json'))
    assert fingerprint['parent'] == fingerprint['current'] == '8105901494783627825'
    for archive in nested.values():
        archive.close()
print('Verified numeric refusals, sanitizer counterexamples, immutable certificate and retained consumers.')
