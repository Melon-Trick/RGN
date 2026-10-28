"""Verify the two real Runner publication consumers and their retained reports."""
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
    root = folder.parents[3]
    q = json.loads((folder / 'qualification.json').read_text())
    assert sha((folder / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    with tarfile.open(folder / 'evidence.tar.xz', 'r:xz') as archive:
        def read(name):
            return archive.extractfile(name).read()
        manifest = json.loads(read('MANIFEST.json'))
        assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = read(name)
            assert len(data) == entry['bytes'] and sha(data) == entry['sha256'], name
        assert sum(x['bytes'] for x in manifest.values()) == q['raw_bytes']
        expected = {'rgn.editor-action-reservations', 'rgn.editor-composed-dynamics'}
        for name in q['receipts'].values():
            receipt = json.loads(read(name))
            assert receipt['passed'] and all(s['passed'] for s in receipt['stages'])
            assert not receipt['selection']['java'] and not receipt['selection']['python']
            assert receipt['change_inventory'] == 'declared-paths'
            cases = list(ET.fromstring(read(name.rsplit('/', 1)[0] + '/tests.xml')).iter('testcase'))
            assert {case.get('name') for case in cases} == expected
            assert all(case.find('failure') is None and case.find('skipped') is None for case in cases)
        assert json.loads(read('owner/production-before.json')) == json.loads(read('owner/production-after.json'))
        review = json.loads(read('owner/review.json'))
        assert all(value == (1 if name.endswith('-cognitive') else 0) for name, value in review.items())
        for name, complexity in [('action_reservation_tests', 204), ('composed_dynamics_tests', 129)]:
            log = read('owner/' + name + '-cognitive.log')
            assert ("function 'main' has cognitive complexity of " + str(complexity)).encode() in log
            assert log.count(b'error:') == 1
        plan = json.loads(read('owner/permanent-scope-plan.json'))
        assert plan['selection'] == {
            'targets': ['rgn.editor-action-reservation-tests', 'rgn.editor-composed-dynamics-tests'],
            'tests': ['editor-action-reservations', 'editor-composed-dynamics'], 'java': False, 'python': False}
        assert json.loads(read('owner/linux/exit.json')) == {'development': 0}
        facts = json.loads(read('owner/facts.json'))
        comparison = json.loads(read('owner/historical-comparison.json'))
        reference_path = root / comparison['reference']
        assert sha(reference_path.read_bytes()) == comparison['archive_sha256']
        with tarfile.open(reference_path, 'r:xz') as reference:
            for platform in ['windows', 'linux']:
                base = 'outputs/windows' if platform == 'windows' else 'owner/linux/outputs'
                fact = facts[platform]
                assert (fact['reservation_journeys'], fact['initial_reports'], fact['reserved_actor_arrivals'],
                        fact['reserved_completed_actions'], fact['reserved_observations_checked']) == (24, 2, 32, 80, 31556)
                for name, expected_sha in comparison['projection_sha256'].items():
                    if not name.startswith('outputs/' + platform + '/'):
                        continue
                    old = json.load(reference.extractfile(name))
                    current = json.loads(read(base + '/action-reservation-tests/' + name.rsplit('/', 1)[1]))
                    def projection(report):
                        return {'run': {field: report[field] for field in comparison['root_fields']},
                                'agents': [{field: actor[field] for field in comparison['actor_fields']}
                                           for actor in report['agents']]}
                    assert sha(json.dumps(projection(old), sort_keys=True).encode()) == expected_sha
                    assert sha(json.dumps(projection(current), sort_keys=True).encode()) == expected_sha
                assert len(fact['model_journeys']) == 8
                assert fact['model_observations_checked'] == (6220 if platform == 'windows' else 6216)
                for item in fact['model_journeys']:
                    label = item['label']
                    report = json.loads(read(base + '/composed-dynamics-contracts/' + label + '-run.json'))
                    trace = json.loads(read(base + '/composed-dynamics-contracts/' + label + '-trace.json'))
                    assert report['navigation'] == 'succeeded'
                    assert report['physics'] == 'motion_models_only' and report['verdict'] == 'unverified'
                    assert trace['observation_checks'] == len(trace['trace']) == item['observation_checks']
                    assert trace['actions'] == item['actions'] and trace['measured_steps'] == item['measured_steps']
        assert len(comparison['projection_sha256']) == 52
        for name, expected_sha in q['source_sha256'].items():
            assert sha(read('source/' + name).replace(b'\r\n', b'\n')) == expected_sha
        cleanup = json.loads((folder / 'cleanup.json').read_text(encoding='utf-8-sig'))
        generated = {name: entry for name, entry in manifest.items()
                     if name.startswith('owner/') or name.startswith('outputs/windows/')}
        assert cleanup['removed'] and cleanup['verified_files'] == generated
        assert cleanup['bytes_removed'] == sum(entry['bytes'] for entry in generated.values())
    if check_source:
        for name, expected_sha in q['source_sha256'].items():
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected_sha, name
    print('Runner producers: 32 journeys/OS, metadata, 52 historical projections and production identity verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
