"""Verify the bounded Studio observation-publication correction."""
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
            assert len(data) == entry['bytes'] and sha(data) == entry['sha256'], name
        assert sum(entry['bytes'] for entry in manifest.values()) == q['raw_bytes']
        for label, name in q['receipts'].items():
            receipt = json.loads(read(name))
            prefix = name.rsplit('/', 1)[0]
            cases = {c.get('name'): c for c in ET.fromstring(read(prefix + '/tests.xml')).iter('testcase')}
            single = label in {'windows-before', 'windows-frame-final', 'linux-final'}
            expected = {'rgn.editor-actor-frame'} | (set() if single else {'rgn.editor-actor-motion'})
            assert set(cases) == expected
            assert not receipt['selection']['java'] and not receipt['selection']['python']
            assert receipt['change_inventory'] == 'declared-paths'
            failures = {name for name, case in cases.items() if case.find('failure') is not None}
            assert failures == ({'rgn.editor-actor-frame'} if label == 'windows-before' else
                                {'rgn.editor-actor-motion'} if label == 'windows' else set())
            assert receipt['passed'] == (not failures)
            assert all(case.find('skipped') is None for case in cases.values())
            if not failures:
                assert all(stage['passed'] for stage in receipt['stages'])
        for name in ['owner/windows-frame-output.log', 'owner/linux-final/frame-output.log']:
            output = read(name).decode('utf-8-sig')
            for token in ['actor_metadata_acceleration_refusals=1296',
                          'actor_metadata_orientation_refusals=576',
                          'actor_metadata_model_refusals=324', 'actor_metadata_support_refusals=72',
                          'actor_metadata_derived_refusals=1 valid_publications=6',
                          'actor_frame_refusals=36 actor_frame_growth_failures=3 actor_frame_trace_limits=4']:
                assert token in output, token
        for name in ['owner/linux-final/frame-memory.log', 'owner/linux/motion-memory.log']:
            memory = read(name)
            assert b'ERROR SUMMARY: 0 errors' in memory and b'in use at exit: 0 bytes in 0 blocks' in memory
        assert json.loads(read('owner/linux/exit.json')) == {'development': 0, 'frame': 0, 'motion': 0}
        assert json.loads(read('owner/linux-final/exit.json')) == {'development': 0, 'frame': 0}
        review = json.loads(read('owner/review.json'))
        assert review.pop('actor_frame_publication_tests-strict') == 1 and not any(review.values())
        assert not any(json.loads(read('owner/review-final.json')).values())
        assert json.loads(read('owner/native-before.json')) == json.loads(read('owner/native-after.json'))
        for name, expected in q['source_sha256'].items():
            assert sha(read('source/' + name).replace(b'\r\n', b'\n')) == expected
        plan = json.loads(read('owner/permanent-scope-plan.json'))
        assert plan['selection']['targets'] == ['rgn.editor-actor-frame-tests', 'rgn.editor-actor-motion-tests']
        cleanup = json.loads((folder / 'cleanup.json').read_text(encoding='utf-8-sig'))
        expected_files = {name.removeprefix('owner/'): entry for name, entry in manifest.items()
                          if name.startswith('owner/')}
        assert cleanup['removed'] and cleanup['verified_files'] == expected_files
        assert cleanup['bytes_removed'] == sum(entry['bytes'] for entry in expected_files.values())
    if check_source:
        root = folder.parents[3]
        for name, expected in q['source_sha256'].items():
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    print('Studio publication: 2269 refusals/OS, valid controls, retained failures, reviews and memory verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
