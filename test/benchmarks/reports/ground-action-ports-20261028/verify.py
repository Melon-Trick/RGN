"""Verify only the retained Ground action-port matrices and their direct regressions."""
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
    expected = {'rgn.c-api-ground-jump-journey', 'rgn.c-api-ground-action-publication',
                'rgn.c-api-ground-terminal-notifications'}
    outputs = {
        'rgn.c-api-ground-jump-journey': 'opaque_c_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24',
        'rgn.c-api-ground-action-publication': 'c_publication_rejected_arrivals=24 mid_flight=24 after_ack=24 wrong_floor=24 lost_support=48',
        'rgn.c-api-ground-terminal-notifications': 'c_terminal_unknown=48 unsupported=48 wrong_floor=48 cancelled=48 failed=48'}
    with zipfile.ZipFile(folder / 'evidence.zip') as archive:
        manifest = json.loads(archive.read('MANIFEST.json'))
        assert set(archive.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = archive.read(name)
            assert sha(data) == entry['sha256'] and len(data) == entry['bytes'], name
        assert len(manifest) == q['retention']['raw_files']
        assert sum(entry['bytes'] for entry in manifest.values()) == q['retention']['raw_bytes']
        assert json.loads(archive.read('scratch/linux-cleanup.json'))['logical_bytes'] == q['retention']['linux_tmp_bytes']
        assert json.loads(archive.read('scratch/accidental-cache-cleanup.json'))['logical_bytes'] == q['retention']['accidental_cache_bytes']
        for platform, receipt in q['receipts'].items():
            run = json.loads(archive.read(receipt))
            assert run['passed'] and all(stage['passed'] for stage in run['stages'])
            assert set(run['selected_tests']) == expected
            assert not run['selection']['java'] and not run['selection']['python']
            assert run['change_inventory'] == 'declared-paths'
            prefix = receipt.rsplit('/', 1)[0]
            cases = {c.get('name'): c for c in ET.fromstring(archive.read(prefix + '/tests.xml')).iter('testcase')}
            assert set(cases) == expected and all(c.find('failure') is None for c in cases.values())
            for name, text in outputs.items():
                assert cases[name].find('system-out').text.strip() == text
            java = json.loads(archive.read('scratch/java-' + platform + '-result.json'))
            assert java['exit_code'] == 0 and java['main'] == 'fr.vriege.rgn.JavaGroundActionPublicationTest'
            assert java['tasks'] == ['nativeTest']
            log = archive.read('scratch/' + java['log']).decode()
            assert 'BUILD SUCCESSFUL' in log
            for text in outputs.values():
                assert text.replace('opaque_c_generated', 'java_generated').replace('c_publication', 'java_publication').replace('c_terminal', 'java_terminal') in log
        assert archive.read('scratch/production-before.json') == archive.read('scratch/production-after.json')
        windows_environment = '''    if(WIN32)
        set_tests_properties(rgn.c-api-ground-terminal-notifications PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:rgn_c>")
    endif()
'''
        tested = archive.read('scratch/linux-tested-CMakeLists.txt').decode().replace('\r\n', '\n')
        final = archive.read('scratch/after/native/tests/CMakeLists.txt').decode().replace('\r\n', '\n')
        assert final.count(windows_environment) == 1 and final.replace(windows_environment, '') == tested
        assert not any(json.loads(archive.read('scratch/java-imports.json')).values())
        for unit in ['c_api_ground_jump_journey_tests', 'c_api_ground_action_publication_tests']:
            for kind in ['strict', 'cognitive', 'header-strict', 'header-cognitive']:
                assert not archive.read('scratch/' + unit + '-' + kind + '.txt').strip()
        for label in ['publication', 'terminal']:
            assert archive.read('scratch/memory-' + label + '.exit').strip() == b'0'
            log = archive.read('scratch/memory-' + label + '.log')
            assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
        for name, digest in q['source_sha256'].items():
            assert sha(archive.read('scratch/after/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((folder.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    for name, digest in q['visual_sha256'].items():
        data = (folder / name).read_bytes()
        assert sha(data.replace(b'\r\n', b'\n') if name.endswith('.csv') else data) == digest
    print('ground-action-ports: three C contracts and selected Java main per OS; 144 publication +240 terminal +120 historical cases/port/OS; scoped reviews, memory and unchanged production libraries verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
