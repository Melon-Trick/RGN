"""Validate only the retained Studio action settings qualification."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import tarfile


class Archive:
    def __init__(self, path):
        self.tar = tarfile.open(path, 'r:xz')
    def __enter__(self):
        return self
    def __exit__(self, *args):
        self.tar.close()
    def namelist(self):
        return self.tar.getnames()
    def read(self, name):
        return self.tar.extractfile(name).read()


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / 'qualification.json').read_text())
    assert sha((folder / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    shared = {'rgn.editor-action-settings', 'rgn.editor-action-continuation',
              'rgn.editor-actor-codec', 'rgn.editor-action-reservations',
              'rgn.editor-dynamics', 'rgn.configuration-contract',
              'rgn.numeric-default-baseline', 'rgn.editor-serialization-keys'}
    with Archive(folder / 'evidence.tar.xz') as archive:
        manifest = json.loads(archive.read('MANIFEST.json'))
        assert set(archive.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = archive.read(name)
            assert sha(data) == entry['sha256'] and len(data) == entry['bytes'], name
        assert len(manifest) == q['retention']['raw_files']
        assert sum(v['bytes'] for v in manifest.values()) == q['retention']['raw_bytes']
        for platform, receipt in q['receipts'].items():
            r = json.loads(archive.read(receipt))
            assert r['passed'] and all(s['passed'] for s in r['stages'])
            assert r['change_inventory'] == 'declared-paths'
            assert not r['selection']['java'] and not r['selection']['python']
            prefix = receipt.rsplit('/', 1)[0]
            cases = {c.get('name'): c for c in ET.fromstring(archive.read(prefix + '/tests.xml')).iter('testcase')}
            expected = shared | ({'rgn.editor-action-controls'} if platform == 'windows' else set())
            assert set(cases) == set(r['selected_tests']) == expected
            assert all(c.find('failure') is None and c.find('skipped') is None for c in cases.values())
            settings = cases['rgn.editor-action-settings'].find('system-out').text
            for token in ['defaults=6 roundtrip=6 legacy=1 invalid_counts=6 schema=11',
                          'gravity=9', 'sampling=9 budget_refusals=9 exact_points=9',
                          'plan_refusals=2 authored_budget_refusals=6 deadline_refusals=2 arrivals=2',
                          'tolerance_arrivals=4 edge_clearance=3']:
                assert token in settings, token
            assert cases['rgn.editor-action-continuation'].find('system-out').text.count('arrival=1') == 4
            if platform == 'windows':
                assert 'action_controls_float=1 count=1 source_invalidated=1 other_preserved=1' in cases['rgn.editor-action-controls'].find('system-out').text
            for base_name in q['default_guides']:
                before = json.loads(archive.read('owner/baseline-guides-windows/' + base_name))
                after = json.loads(archive.read('outputs/' + platform + '/action-continuation-tests/' + base_name))
                assert [a['action_guides'] for a in before['agents']] == [a['action_guides'] for a in after['agents']]
            final = [n for n in manifest if n.startswith('outputs/' + platform + '/action-continuation-tests/') and '-initial' not in n]
            assert len(final) == 4
            for name in final:
                r = json.loads(archive.read(name))
                assert r['navigation'] == 'succeeded' and r['physics'] == 'not_simulated'
                assert r['verdict'] == 'unverified' and not r['error']
        red = q['red_receipt']
        assert not json.loads(archive.read(red))['passed']
        assert b'later geometry refusal cannot overwrite the exhausted budget source' in archive.read(red.rsplit('/', 1)[0]+'/tests.log')
        assert archive.read('owner/native-before.json') == archive.read('owner/native-after.json')
        old = json.loads(archive.read('owner/old-reader-compatibility.json'))
        assert old[0]['version'] == 10 and old[0]['exit'] != 2
        assert old[1]['version'] == 11 and old[1]['exit'] == 2 and 'Version de scene inconnue' in old[1]['stderr']
        assert b'BUILD SUCCESSFUL' in archive.read('owner/java-compile.log')
        assert b'Ran 9 tests' in archive.read('owner/scope-contracts.log') and b'OK' in archive.read('owner/scope-contracts.log')
        for name in q['strict_logs']:
            assert b'error:' not in archive.read(name), name
        assert b'error:' not in archive.read('owner/cognitive/current-action_trajectory.cpp.log')
        errors = [line for line in archive.read('owner/review/action_session-qualified.cpp.log').decode().splitlines() if 'error:' in line]
        assert len(errors) == 1 and "function 'step' has cognitive complexity of 30" in errors[0]
        assert archive.read('owner/memory-codec/exit').strip() == b'0'
        assert archive.read('owner/memory/exit').strip() == b'132'
        assert b'Unrecognised instruction' in archive.read('owner/memory/memory.log')
        memory = archive.read('owner/memory-codec/memory.log')
        assert b'ERROR SUMMARY: 0 errors' in memory and b'in use at exit: 0 bytes in 0 blocks' in memory
        for name, expected in q['source_sha256'].items():
            assert sha(archive.read('source/' + name).replace(b'\r\n', b'\n')) == expected
            if check_source:
                assert sha((folder.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, digest in q['artifacts'].items():
        data = (folder / name).read_bytes()
        if name != 'metrics.png':
            data = data.replace(b'\r\n', b'\n')
        assert sha(data) == digest, name
    print('Studio action settings: retained scoped receipts, guides, contracts and limits verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
