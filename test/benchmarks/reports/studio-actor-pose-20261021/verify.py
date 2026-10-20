"""Verify this scoped Studio correction; --current compares source/SDK identities too."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    root = base.parents[3]
    proof = json.loads((base / 'qualification.json').read_text(encoding='utf-8'))
    assert proof['passed'] and not proof['collective_continuation_integrated']
    assert not proof['remaining_closed']
    assert digest((base / 'evidence.zip').read_bytes()) == proof['archive_sha256']
    with zipfile.ZipFile(base / 'evidence.zip') as archive:
        def read(name):
            return json.loads(archive.read(name))

        assert set(archive.namelist()) == set(proof['entries'])
        assert 'frozen/docs/edgn/steering.txt' not in archive.namelist()
        for name, expected in proof['entries'].items():
            assert digest(archive.read(name)) == expected, name
        for name, expected in proof['source_files'].items():
            assert digest(archive.read('frozen/' + name).replace(b'\r\n', b'\n')) == expected, name
            if args.current:
                assert digest((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for platform in ['windows', 'linux']:
            prefix = 'validation/' + platform + '/'
            result = read(prefix + 'regression.json')
            assert result['passed'] and result['tests'] == 17
            assert all(stage['passed'] for stage in result['stages'])
            tests = ET.fromstring(archive.read(prefix + 'tests.xml'))
            assert tests.get('tests') == '17'
            assert all(int(tests.get(key, 0)) == 0 for key in ['failures', 'errors', 'disabled', 'skipped'])
            names = {test.get('name') for test in tests.findall('testcase')}
            assert names == set(result['selected_tests'])
            assert {'rgn.editor-actor-motion', 'rgn.editor-reservations', 'rgn.editor-reservation-resume',
                    'rgn.editor-cbs-reservations', 'rgn.editor-cbs-bounded', 'rgn.editor-action-reservations',
                    'rgn.editor-action-continuation', 'rgn.editor-intent-step-stopping',
                    'rgn.editor-reservation-corpus', 'rgn.ground-motion-corpus'} <= names
            owner = next(test for test in tests.findall('testcase') if test.get('name') == 'rgn.editor-actor-motion')
            assert 'actor_pose_variants=12' in (owner.findtext('system-out') or '')
        red = ET.fromstring(archive.read('red/tests.xml'))
        assert red.get('tests') == '1' and red.get('failures') == '1'
        assert red.find('testcase').get('name') == 'rgn.editor-actor-motion'
        assert b'support must certify the acknowledged full action state actually published' in archive.read('red/tests.xml')
        for phase in ['review', 'memory']:
            data = read(phase + '/qualification.json')
            assert data['passed'] and all(stage['exit'] == 0 for stage in data['stages'])
            for name, expected in data['sources'].items():
                assert digest(archive.read('frozen/' + name)) == expected, (phase, name)
        memory = archive.read('memory/memcheck.log')
        assert b'ERROR SUMMARY: 0 errors' in memory and b'All heap blocks were freed -- no leaks are possible' in memory
        assert b'399 allocs, 399 frees' in memory
        assert b'actor_pose_variants=12' in archive.read('memory/sanitized.log')
        assert len(read('review/qualification.json')['stages']) == 9
        identity = read('native-sdk-identity.json')
        inherited = read('inherited/native-final-links.json')
        assert inherited['passed'] and len(inherited['rows']) == 21
        assert inherited['native_archive_sha256'] == identity['linux']['sha256']
        assert all(row['identical_to_qualified_reference_and_candidate']
                   and row['inherited_original_absolute_contract'] for row in inherited['rows'])
        for platform in ['windows', 'linux']:
            assert identity[platform]['identical_to_qualified_sdk']
            assert identity[platform]['sha256'] == read('inherited/archive-' + platform + '.json')['archives']['candidate']
            if args.current:
                build = 'build/Windows/editor' if platform == 'windows' else 'build/Linux/editor-headless'
                assert digest((root / build / 'native/librgn_native.a').read_bytes()) == identity[platform]['sha256']
        for name, expected in proof['unchanged_native_binding_sources'].items():
            if args.current:
                assert digest((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for direction in ['forward', 'reverse']:
            data = read('visual-inputs/' + direction + '.json')
            assert data['navigation'] == 'succeeded' and data['verdict'] == 'unverified'
            assert len(data['agents']) == 2 and all(actor['terminal_observed']
                and not actor['body_failed'] and not actor['first_failure'] for actor in data['agents'])
            assert all(len(actor['trail']) == data['steps'] + 1 for actor in data['agents'])
    assert digest((base / 'studio-replays.png').read_bytes()) == proof['visual_sha256']
    print('Correctif Studio ciblé vérifié ; publication collective et neuf refus Ground restent ouverts.')


if __name__ == '__main__':
    main()
