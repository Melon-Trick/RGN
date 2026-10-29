"""Verify source ownership evidence and retained observations without rebuilding."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
root = report.parents[3]
q = json.loads((report / 'qualification.json').read_text())
sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
assert sha((report / 'response.png').read_bytes()) == q['visualization_sha256']

def manifest(t):
    for name, expected in json.load(t.extractfile('MANIFEST.json')).items():
        b = t.extractfile(name).read()
        assert len(b) == expected['bytes'] and sha(b) == expected['sha256'], name

def receipt(t, prefix, expected):
    names = [n for n in t.getnames() if n.startswith(prefix) and n.endswith('/regression.json')]
    assert len(names) == 1, names
    r = json.load(t.extractfile(names[0]))
    assert r['passed'] and all(s['passed'] for s in r['stages'])
    assert r['selection']['tests'] == expected
    return r

def cache_data(outer, linux, expected):
    if 'archive_name' in expected:
        return outer.extractfile(expected['archive_name']).read()
    alias = expected['alias']
    data = linux.extractfile(alias['member']).read().replace(b'\r\n', b'\n')
    return data.replace(b'\n', b'\r\n') if alias['newline'] == 'crlf' else data

def compare_capture(before, after, case):
    assert sha(before) == case['parent_sha256'] and sha(after) == case['current_sha256']
    if case['path'].endswith('/summary.json'):
        a, b = json.loads(before), json.loads(after)
        for key in ['initial_query_milliseconds', 'wall_clock_milliseconds']:
            del a['metrics'][key]
            del b['metrics'][key]
        assert a == b
    else:
        assert before == after

tests = ['lab-agent-body', 'lab-update-observation', 'lab-ground-physics',
         'lab-procedural-hills', 'lab-physics-admission', 'jolt-runtime', 'editor-scene-edit']
with tarfile.open(report / 'evidence.tar.xz') as t:
    manifest(t)
    receipt(t, 'owner/windows-reviewed/', tests)
    assert receipt(t, 'owner/scopes/', [])['python_tests'] == ['test_development_scopes.py']
    with tarfile.open(fileobj=io.BytesIO(t.extractfile('owner/linux-evidence.tar.xz').read())) as linux:
        manifest(linux)
        receipt(linux, 'development/', tests)
        r = json.load(linux.extractfile('results.json'))
        assert r['tools_before'] == r['tools_after'] and r['metadata_restored']
        assert r['raw_bytes'] < 67108864
        assert all(r['stages'][str(i) + '-' + mode]['exit'] == 0
                   for i in range(3) for mode in ['strict', 'cognitive'])
        log = linux.extractfile('LastTest.log').read()
        for value in [b'world_input_settings_mutations=60 compared_steps=960',
                      b'world_input_terrain_replacements=3 shared_backing_checks=6',
                      b'world_input_expired_sources=3 world_transfers=6 terrain_transfers=3',
                      b'world_input_early_refusals=1 late_mesh_refusals=1 preserved_steps=16',
                      b'world_input_admitted_replacements=3 replaced_steps=48']:
            assert value in log
        for name, expected in q['cache_files'].items():
            data = cache_data(t, linux, expected)
            assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
        parent = report.parent / 'jolt-runtime-lifetime-20261029'
        parent_q = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == parent_q['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as pt:
            with tarfile.open(fileobj=io.BytesIO(pt.extractfile('owner/linux-evidence.tar.xz').read())) as pl:
                for case in json.load(t.extractfile('owner/parent-comparison.json'))['captures']:
                    name = case['path']
                    compare_capture(cache_data(pt, pl, parent_q['cache_files'][name]),
                                    cache_data(t, linux, q['cache_files'][name]), case)
                for case in json.load(t.extractfile('owner/linux-parent-comparison.json'))['captures']:
                    name = case['path']
                    compare_capture(pl.extractfile(name).read(), linux.extractfile(name).read(), case)
    with tarfile.open(fileobj=io.BytesIO(t.extractfile('owner/linux-before-review-evidence.tar.xz').read())) as old:
        manifest(old)
        r = json.load(old.extractfile('results.json'))
        assert all(r['stages'][str(i) + '-strict']['exit'] == 1 for i in range(3))
    for name, expected in q['source_sha256_lf'].items():
        assert sha(t.extractfile('owner/source/' + name).read()) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    assert b'acceleration_ratio=4' in t.extractfile('owner/parent-configuration-original.log').read()
    assert b'acceleration_ratio=1' in t.extractfile('owner/configuration-original.log').read()
    assert json.load(t.extractfile('owner/configuration.json'))['original']['exit'] == 0
    assert json.load(t.extractfile('owner/legacy-world.json'))['legacy-regression']['exit'] == 1
    for name in ['parent-comparison.json', 'linux-parent-comparison.json']:
        captures = json.load(t.extractfile('owner/' + name))['captures']
        assert len(captures) == 17
        for case in captures:
            assert case.get('semantic_equal', case['equal'])
            if not case['equal']:
                assert set(case['changed_fields']) <= {'metrics.initial_query_milliseconds', 'metrics.wall_clock_milliseconds'}
print('Verified seven direct contracts per OS, five input categories, source provenance and historic captures.')
