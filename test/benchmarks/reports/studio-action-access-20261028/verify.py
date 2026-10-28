"""Verify the bounded Studio authored-access qualification."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source):
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / 'qualification.json').read_text())
    assert sha((folder / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    with tarfile.open(folder / 'evidence.tar.xz', 'r:xz') as archive:
        def read(name):
            return archive.extractfile(name).read()
        manifest = json.loads(read('MANIFEST.json'))
        assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = read(name)
            assert sha(data) == entry['sha256'] and len(data) == entry['bytes'], name
        assert sum(x['bytes'] for x in manifest.values()) == q['retention']['raw_bytes']
        shared = {'rgn.editor-action-settings', 'rgn.editor-action-continuation',
                  'rgn.editor-actor-codec', 'rgn.editor-action-reservations', 'rgn.editor-dynamics',
                  'rgn.configuration-contract', 'rgn.numeric-default-baseline', 'rgn.editor-serialization-keys'}
        tables = {}
        for label, receipt in q['receipts'].items():
            r = json.loads(read(receipt)); prefix = receipt.rsplit('/', 1)[0]
            cases = {c.get('name'): c for c in ET.fromstring(read(prefix + '/tests.xml')).iter('testcase')}
            expected = {'rgn.editor-action-settings'} if label.endswith('final') else shared | ({'rgn.editor-action-controls'} if label.startswith('windows') else set())
            assert set(cases) == set(r['selected_tests']) == expected
            assert not r['selection']['java'] and not r['selection']['python']
            assert r['change_inventory'] == 'declared-paths'
            assert all(c.find('skipped') is None for c in cases.values())
            if label == 'windows-initial':
                assert not r['passed']
                assert {n for n,c in cases.items() if c.find('failure') is not None} == {'rgn.editor-action-settings'}
                assert b'sufficient access allowance completes the same physical path' in read(prefix + '/tests.log')
            else:
                assert r['passed'] and all(s['passed'] for s in r['stages'])
                assert all(c.find('failure') is None for c in cases.values())
            tables[label] = cases
        for platform in ['windows','linux']:
            initial = tables[platform + '-initial']
            final = tables[platform + '-final']
            assert 'action_capability_defaults=9' in initial['rgn.editor-actor-codec'].find('system-out').text
            text = final['rgn.editor-action-settings'].find('system-out').text
            for token in ['defaults=7 roundtrip=7 legacy=2 invalid_counts=6 schema=12',
                          'action_capability_defaults=9',
                          'action_projection_boundaries=108 numeric_scales=3 invalid_cases=17 maximum_range=1',
                          'action_access_cases=16 refusals=8 arrivals=8',
                          'action_access_body_refusals=3', 'action_access_unneeded_link_walks=2']:
                assert token in text, token
            for name in q['guide_names']:
                old=json.loads(read('owner/baseline-guides/'+name))
                new=json.loads(read('outputs/'+platform+'/action-continuation-tests/'+name))
                assert [a['action_guides'] for a in old['agents']]==[a['action_guides'] for a in new['agents']]
            for i in [2,6,10,14]:
                report=json.loads(read(f'outputs/{platform}/action-settings-tests/access-{i}-report.json'))
                assert report['navigation']=='succeeded' and report['physics']=='not_simulated' and report['verdict']=='unverified'
                assert report['agents'][0]['completed_actions']==1
            for i in [0,4,8,12]:
                report=json.loads(read(f'outputs/{platform}/action-settings-tests/access-{i}-report.json'))
                assert report['navigation']=='failed' and report['agents'][0]['completed_actions']==0
            for direction in ['forward','reverse']:
                report=json.loads(read(f'outputs/{platform}/action-settings-tests/access-walk-{direction}.json'))
                assert report['navigation']=='succeeded' and report['agents'][0]['completed_actions']==0
        controls=tables['windows-initial']['rgn.editor-action-controls'].find('system-out').text
        assert 'action_controls_float=2 count=1 source_invalidated=1 other_preserved=1' in controls
        assert read('owner/native-before.json')==read('owner/native-after.json')
        compatibility=json.loads(read('owner/reader-compatibility.json'))
        assert compatibility[0]['schema']==11 and compatibility[0]['exit']!=2
        assert compatibility[1]['schema']==12 and compatibility[1]['exit']==2
        assert read('owner/memory/exit').strip()==b'0'
        memory=read('owner/memory/memory.log')
        assert b'ERROR SUMMARY: 0 errors' in memory and b'in use at exit: 0 bytes in 0 blocks' in memory
        assert b'action_projection_boundaries=108' in read('owner/memory/memory.out')
        assert b'BUILD SUCCESSFUL' in read('owner/java-compile.log')
        assert not read('owner/format.log').strip()
        for name in q['review_logs']:
            assert b'error:' not in read(name), name
        for name,digest in q['source_sha256'].items():
            assert sha(read('source/'+name).replace(b'\r\n',b'\n'))==digest,name
            if check_source:
                assert sha((folder.parents[3]/name).read_bytes().replace(b'\r\n',b'\n'))==digest,name
    for name,digest in q['artifacts'].items():
        data=(folder/name).read_bytes()
        if name!='metrics.png': data=data.replace(b'\r\n',b'\n')
        assert sha(data)==digest,name
    print('Studio access: scoped receipts, permissions, defaults and retained limits verified')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source',action='store_true')
    verify(parser.parse_args().check_source)