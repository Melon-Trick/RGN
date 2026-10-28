"""Check Studio continuation source validity, focused receipts and retained limitations."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source):
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / 'qualification.json').read_text())
    assert sha((folder / 'evidence.zip').read_bytes()) == q['archive_sha256']
    shared = {'rgn.editor-action-continuation', 'rgn.editor-jobs', 'rgn.editor-actor-admission', 'rgn.editor-dynamics'}
    mutation = 'observation_movement=14 program=20 source=2 model=11 actuator=8'
    check = 'source_replaced=1 observation_advanced=1 action_engaged=1 action_completed=1 arrival=1'
    with zipfile.ZipFile(folder / 'evidence.zip') as archive:
        manifest = json.loads(archive.read('MANIFEST.json'))
        assert set(archive.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = archive.read(name)
            assert sha(data) == entry['sha256'] and len(data) == entry['bytes'], name
        assert len(manifest) == q['retention']['raw_files']
        assert sum(item['bytes'] for item in manifest.values()) == q['retention']['raw_bytes']
        assert json.loads(archive.read('scratch/linux-cleanup.json'))['logical_bytes'] == q['retention']['linux_tmp_bytes']
        assert json.loads(archive.read('scratch/journey-copies-cleanup.json'))['logical_bytes'] == q['retention']['journey_copy_bytes']
        for label, receipt in q['receipts'].items():
            run = json.loads(archive.read(receipt))
            prefix = receipt.rsplit('/', 1)[0]
            assert not run['selection']['java'] and not run['selection']['python']
            assert run['change_inventory'] == 'declared-paths'
            cases = {case.get('name'): case for case in ET.fromstring(archive.read(prefix + '/tests.xml')).iter('testcase')}
            if label == 'red-windows':
                assert not run['passed'] and set(cases) == {'rgn.editor-action-continuation'}
                assert cases['rgn.editor-action-continuation'].find('failure') is not None
                assert b'an earlier continuation cannot replace an engaged action' in archive.read(prefix + '/tests.log')
                continue
            expected = shared | ({'rgn.editor-input'} if label == 'windows' else set())
            assert set(cases) == set(run['selected_tests']) == expected
            assert run['passed'] and all(stage['passed'] for stage in run['stages'])
            assert all(case.find('failure') is None for case in cases.values())
            assert cases['rgn.editor-actor-admission'].find('system-out').text.strip() == mutation
            assert cases['rgn.editor-action-continuation'].find('system-out').text.count(check) == 4
            assert 'dynamics contracts passed' in cases['rgn.editor-dynamics'].find('system-out').text
            assert 'isolation, stale revision, failure and retry passed' in cases['rgn.editor-jobs'].find('system-out').text
            if label == 'windows':
                assert 'application_fresh_publication=2 stale_refusal=2 arrivals=4' in cases['rgn.editor-input'].find('system-out').text
                assert 'rgn.editor' in run['selection']['targets']
            else:
                assert 'rgn.editor' not in run['selection']['targets']
        assert archive.read('scratch/production-before.json') == archive.read('scratch/production-after.json')
        for name in q['review_units']:
            for mode in ['strict', 'cognitive']:
                assert not archive.read('scratch/' + name + '-' + mode + '.txt').strip()
        assert archive.read('scratch/memory.exit').strip() == b'0'
        log = archive.read('scratch/memory.log')
        assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
        assert mutation.encode() in archive.read('scratch/memory.out')
        for platform in ['windows', 'linux']:
            names = [name for name in manifest if name.startswith('scratch/journeys-' + platform + '/')]
            assert len(names) == 4
            for name in names:
                report = json.loads(archive.read(name))
                # Body sweeps/held landing do not turn this kinematic host into simulated physics.
                assert report['navigation'] == 'succeeded' and report['physics'] == 'not_simulated'
                assert report['verdict'] == 'unverified' and not report['error']
                assert all(a['navigation'] == 'succeeded' and not a['body_failed'] and a['terminal_observed']
                           and a['completed_actions'] > 0 for a in report['agents'])
        for name, digest in q['source_sha256'].items():
            assert sha(archive.read('scratch/after/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((folder.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    for name, digest in q['visual_sha256'].items():
        data = (folder / name).read_bytes()
        assert sha(data.replace(b'\r\n', b'\n') if name.endswith('.csv') else data) == digest
    print('studio-continuation-validity: red retained; five Windows/four Linux direct contracts, 55 field mutations, four action journeys per OS, four Windows publication journeys, scoped reviews/memory and unchanged native libraries verified; physics remains unverified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
