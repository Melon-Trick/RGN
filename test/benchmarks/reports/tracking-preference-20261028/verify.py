"""Verify ownership extraction while retaining the unresolved Recast deadline."""
import argparse
import csv
import hashlib
import io
import json
import lzma
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def unpack(raw):
    with tarfile.open(fileobj=io.BytesIO(raw), mode='r:xz') as archive:
        return {m.name.removeprefix('./'): archive.extractfile(m).read() for m in archive if m.isfile()}


def verify(check_source):
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    q = json.loads((folder / 'qualification.json').read_text())
    cleanup = json.loads((folder / 'cleanup.json').read_text(encoding='utf-8-sig'))
    assert cleanup['evidence_sha256'] == q['archive_sha256'] and cleanup['configured_builds_retained']
    archive = (folder / 'evidence.tar.xz').read_bytes()
    assert sha(archive) == q['archive_sha256']
    data = unpack(archive)
    manifest = json.loads(data['MANIFEST.json'])
    assert set(data) == set(manifest) | {'MANIFEST.json'}
    for name, entry in manifest.items():
        assert len(data[name]) == entry['bytes'] and sha(data[name]) == entry['sha256'], name
    native = {'rgn.' + n for n in ['velocity-envelope', 'path-following', 'movement-controller',
                                  'controller-frontier', 'controller-lookahead',
                                  'controller-lookahead.hermite', 'controller-lookahead.catmull',
                                  'controller-lookahead.natural']}
    trace = {'rgn.editor-route-trace'}

    def receipt(items, prefix, expected, failed):
        names = [n for n in items if n.startswith(prefix) and n.endswith('/regression.json')]
        assert len(names) == 1, names
        name = names[0]
        r = json.loads(items[name])
        assert not r['selection']['java'] and not r['selection']['python']
        assert r['passed'] == (not failed)
        cases = list(ET.fromstring(items[name.rsplit('/', 1)[0] + '/tests.xml']).iter('testcase'))
        assert {c.get('name') for c in cases} == expected
        assert {c.get('name') for c in cases if c.find('failure') is not None or c.find('error') is not None} == failed
        assert not any(c.find('skipped') is not None for c in cases)
        return items[name.rsplit('/', 1)[0] + '/tests.log']

    receipt(data, 'owner/windows-qualified/', native | trace, trace)
    receipt(data, 'owner/windows-reviewed/', trace | {'rgn.velocity-envelope'}, trace)
    receipt(data, 'owner/windows-vectors/', trace, trace)
    receipt(data, 'owner/windows-heading-natural/', {'rgn.controller-lookahead.natural'}, {'rgn.controller-lookahead.natural'})
    natural = receipt(data, 'owner/windows-preference-contracts/', native - {'rgn.path-following', 'rgn.movement-controller'}, {'rgn.controller-lookahead.natural'})
    assert b'every observed frame needs a certified command' in natural
    win = unpack(data['owner/windows-before-output.tar.xz'])
    final = unpack(data['owner/windows-reviewed-output.tar.xz'])
    vectors = unpack(data['owner/windows-vectors-output.tar.xz'])
    linux = {}
    for label, expected in [('linux', native | trace), ('linux-baseline', trace),
                            ('linux-restored', trace | {'rgn.velocity-envelope'}), ('linux-vectors', trace)]:
        items = unpack(data['owner/' + label + '/evidence.tar.xz'])
        receipt(items, 'development/', expected, trace)
        assert items['exit'].strip() == b'1'
        linux[label] = {n.removeprefix('outputs/'): v for n, v in items.items() if n.startswith('outputs/')}
        if label == 'linux':
            assert b'tracking_preference_frames=12 categories=5' in items['native-output.log']

    def compare(before, after, enriched):
        names = {n for n in before if n.endswith('.csv')}
        assert len(names) == 5
        count = 0
        for name in names:
            assert before[name] == after[name], name
            old = list(csv.DictReader(io.StringIO(before[name].decode())))
            new = list(csv.DictReader(io.StringIO(enriched[name].decode())))
            assert len(old) == len(new)
            for a, b in zip(old, new):
                assert {k: b[k] for k in a} == a
                for axis in 'xyz':
                    assert b['command_v' + axis] == b['preferred_v' + axis] == b['v' + axis]
            count += len(new)
        assert count == 5275
        report = json.loads(enriched['recast-1-0-0.json'])
        assert report['steps'] == 1800 and report['navigation'] == 'incomplete'
        assert report['agents'][0]['first_failure'] is None

    compare(win, final, vectors)
    compare(linux['linux-baseline'], linux['linux-restored'], linux['linux-vectors'])
    reference = unpack(data['owner/linux-baseline/evidence.tar.xz'])
    build_name = next(n for n in reference if n.endswith('/build.log'))
    assert b'Building CXX object' in reference[build_name] and b'movement_controller.cpp.o' in reference[build_name]
    baseline_hashes = json.loads(data['owner/baseline-source-proof.json'])
    assert sha(data['owner/baseline-movement_controller.cpp'].replace(b'\r\n', b'\n')) == baseline_hashes['native/src/motion/control/movement_controller.cpp']
    assert sha(data['owner/baseline-report_tests.cpp'].replace(b'\r\n', b'\n')) == baseline_hashes['tools/editor/tests/report_tests.cpp']
    assert not json.loads(data['owner/baseline-overlay-attempt.json'])['usable']
    assert json.loads(data['owner/linux-final-native-sha.json']) == json.loads(data['owner/linux-restored-native-sha.json']) == json.loads(data['owner/linux-vectors-native-sha.json'])
    assert json.loads(data['owner/pre-review-native-sha.json']) == json.loads(data['owner/post-review-native-sha.json'])
    reviews = json.loads(data['owner/review.json'])
    assert all(v['exit'] == 0 for k, v in reviews.items() if k.endswith('/strict'))
    assert json.loads(data['owner/trace-final-review.json'])['strict']['exit'] == 0
    assert b'complexity of 26' in data['owner/baseline-movement_controller.cpp-cognitive.log']
    assert b'complexity of 26' in data['owner/movement_controller-cognitive.log']
    assert b'complexity of 72' in data['owner/baseline-report_tests.cpp-cognitive.log']
    assert b'complexity of 71' in data['owner/trace-final-cognitive.log']
    assert json.loads(data['owner/memory/exit.json']) == {'exit': 0}
    assert b'ERROR SUMMARY: 0 errors' in data['owner/memory/memory.log']
    assert b'in use at exit: 0 bytes in 0 blocks' in data['owner/memory/memory.log']
    assert b'tracking_preference_frames=12 categories=5' in data['owner/memory/output.log']
    profiles = list(csv.DictReader(lzma.open(folder / 'profile.csv.xz', 'rt', newline='')))
    aliases = {'conserve': win,
               'cap_filtre_rejete': unpack(data['owner/heading-candidate-output.tar.xz']),
               'preference_filtree_rejetee': unpack(data['owner/preference-candidate-output.tar.xz'])}
    assert len(profiles) == 5400
    for label, items in aliases.items():
        raw = list(csv.DictReader(io.StringIO(items['recast-1-0-0.csv'].decode())))
        shown = [r for r in profiles if r['variant'] == label]
        distance = 0.
        for actual, recorded in zip(raw, shown, strict=True):
            distance += float(actual['chord'])
            assert float(recorded['distance']) == distance
            assert recorded['seconds'] == actual['seconds']
            assert recorded['command_speed'] == actual['command_speed']
            assert recorded['observed_speed'] == actual['speed']
    for name, digest in q['source_sha256'].items():
        assert sha(data['source/' + name]) == digest
        if check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    print('Tracking preference: eight native passes/OS, unchanged traces and retained Recast refusal verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
