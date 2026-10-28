"""Verify only the retained native multi-action lifecycle qualification."""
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
        assert sum(entry['bytes'] for entry in manifest.values()) == q['raw_bytes']
        for label, name in q['receipts'].items():
            receipt = json.loads(read(name))
            assert receipt['selection'] == q['selection']
            assert receipt['change_inventory'] == 'declared-paths'
            assert receipt['passed'] == (label not in {'windows-baseline', 'windows-diagnostic'})
            prefix = name.rsplit('/', 1)[0]
            cases = list(ET.fromstring(read(prefix + '/tests.xml')).iter('testcase'))
            assert len(cases) == 1 and cases[0].get('name') == 'rgn.engine-action-execution'
            assert cases[0].find('skipped') is None
            assert (cases[0].find('failure') is None) == receipt['passed']
            if receipt['passed']:
                assert all(stage['passed'] for stage in receipt['stages'])
        for name in ['owner/windows-output.log', 'owner/linux/memory-output.log']:
            output = read(name).decode('utf-8-sig')
            assert output.count('actions=1 rejected_proposals=33') == 10
            assert output.count('composition_case ') == 48
            assert output.count('composition_journeys=24 acknowledged=48') == 2
            assert output.count('composition_rejected_requests=12 replacements=12 '
                                'accepted_failures_recovered=12 cancellations_recovered=36') == 2
            assert 'composition_port=service' in output and 'composition_port=engine' in output
        assert json.loads(read('owner/linux/exit.json')) == {'development': 0, 'memory': 0}
        memory = read('owner/linux/memory.log')
        assert b'ERROR SUMMARY: 0 errors' in memory
        assert b'in use at exit: 0 bytes in 0 blocks' in memory
        assert json.loads(read('owner/native-before.json')) == json.loads(read('owner/native-after.json'))
        assert b'error:' not in read('owner/strict-final.log')
        assert b'error:' not in read('owner/cognitive-fixture.log')
        assert b"function 'exercise' has cognitive complexity of 53" in read('owner/cognitive.log')
        plan = json.loads(read('owner/permanent-scope-plan.json'))
        assert plan['selection'] == q['selection']
        for name, expected in q['source_sha256'].items():
            assert sha(read('source/' + name).replace(b'\r\n', b'\n')) == expected
        cleanup = json.loads((folder / 'cleanup.json').read_text(encoding='utf-8-sig'))
        assert cleanup['removed']
        expected_files = {name.removeprefix('owner/'): entry for name, entry in manifest.items()
                          if name.startswith('owner/')}
        assert cleanup['verified_files'] == expected_files
        assert cleanup['bytes_removed'] == sum(entry['bytes'] for entry in expected_files.values())
    if check_source:
        root = folder.parents[3]
        for name, expected in q['source_sha256'].items():
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    print('action composition: five categories, both native owners/OS, retained failures and memory verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
