"""Verify retained actor-frame evidence; --current also compares present sources/SDKs."""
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
    assert proof['passed'] and not proof['native_continuation_integrated']
    assert not proof['remaining_closed']
    assert digest((base / 'evidence.zip').read_bytes()) == proof['archive_sha256']
    with zipfile.ZipFile(base / 'evidence.zip') as archive:
        def read(name):
            return json.loads(archive.read(name))

        assert set(archive.namelist()) == set(proof['entries'])
        assert not any(name.endswith('docs/edgn/steering.txt') for name in archive.namelist())
        for name, expected in proof['entries'].items():
            assert digest(archive.read(name)) == expected, name
        for name, expected in proof['source_files'].items():
            assert digest(archive.read('frozen/' + name).replace(b'\r\n', b'\n')) == expected, name
            if args.current:
                assert digest((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
        for platform in ['windows', 'linux']:
            prefix = 'validation/' + platform + '/'
            result = read(prefix + 'regression.json')
            assert result['passed'] and result['tests'] == 31
            assert all(stage['passed'] for stage in result['stages'])
            tests = ET.fromstring(archive.read(prefix + 'tests.xml'))
            assert tests.get('tests') == '31'
            assert all(int(tests.get(key, 0)) == 0 for key in ['failures', 'errors', 'skipped', 'disabled'])
            names = {test.get('name') for test in tests.findall('testcase')}
            assert names == set(result['selected_tests'])
            assert {'rgn.editor-actor-frame', 'rgn.editor-frame-recording', 'rgn.editor-actor-motion',
                    'rgn.editor-reservations', 'rgn.editor-reservation-resume',
                    'rgn.editor-cbs-reservations', 'rgn.editor-cbs-bounded',
                    'rgn.editor-action-reservations', 'rgn.editor-action-continuation',
                    'rgn.editor-intent-step-stopping', 'rgn.editor-reservation-corpus',
                    'rgn.ground-motion-corpus'} <= names
            java = archive.read(prefix + 'java.log')
            assert b'RGN Java binding test suite passed' in java
            assert b':verifyPublication' in java and b'BUILD SUCCESSFUL' in java
        for phase, count in [('windows-final', 5), ('windows-format', 5), ('windows-gui', 4), ('windows-visual', 1), ('linux-first', 5), ('linux-format', 5)]:
            result = read('validation/' + phase + '/regression.json')
            assert result['passed'] and result['tests'] == count
            assert all(stage['passed'] for stage in result['stages'])
        final = ET.fromstring(archive.read('validation/windows-final/tests.xml'))
        owner = next(t for t in final.findall('testcase') if t.get('name') == 'rgn.editor-actor-frame')
        output = owner.findtext('system-out') or ''
        for fact in ['actor_frame_refusals=36', 'actor_frame_growth_failures=3', 'actor_frame_trace_limits=4']:
            assert fact in output
        red = read('reference-red/qualification.json')
        assert red['reference_commit'] == proof['reference_commit']
        assert [(s['name'], s['exit']) for s in red['stages']] == [('compile', 0), ('red', 3)]
        assert b'legacy_actor_pose_prefix=2' in archive.read('reference-red/red.log')
        # The final recording test extends the six-unit review. Its earlier
        # version remains retained; final coverage uses the overlay's hash.
        reviewed = {}
        for phase in ['review', 'review-recording', 'review-encode']:
            data = read(phase + '/qualification.json')
            assert data['passed'] and all(stage['exit'] == 0 for stage in data['stages'])
            reviewed.update(data['sources'])
        assert len(reviewed) == 6
        for name, expected in reviewed.items():
            assert digest(archive.read('frozen/' + name)) == expected, name
        formatting = read('format.json')
        assert formatting['passed'] and len(formatting['rows']) == 17
        for row in formatting['rows']:
            assert row['passed']
            assert not row['remaining_edits'] or row['remaining_edits'] == row['inherited_edits']
            assert digest(archive.read('frozen/' + row['file'])) == row['sha256']
        memory = read('memory/qualification.json')
        assert memory['passed'] and all(s['exit'] == 0 for s in memory['stages'])
        assert memory['sdk_sha256'] == read('native-sdk-identity.json')['linux']['sha256']
        for name, expected in memory['sources'].items():
            assert digest(archive.read('frozen/' + name)) == expected, name
        for target in ['rgn.editor-actor-frame-tests', 'rgn.editor-frame-recording-tests']:
            log = archive.read('memory/memcheck-' + target + '.log')
            assert b'ERROR SUMMARY: 0 errors' in log
            assert b'All heap blocks were freed -- no leaks are possible' in log
            stage = next(s for s in memory['stages'] if s['name'] == 'memcheck-' + target)
            assert '--soname-synonyms=somalloc=nouserintercepts' in stage['command']
        assert b'actor_frame_refusals=36' in archive.read('memory/sanitized.log')
        assert b'actor_frame_growth_failures=3' in archive.read('memory/memcheck-rgn.editor-actor-frame-tests.log')
        assert not read('rejected/include-review/qualification.json')['passed']
        assert not read('rejected/memcheck-interception/qualification.json')['passed']
        assert b'trace admission failure precedes every synchronization' in archive.read(
            'rejected/memcheck-interception/memcheck-rgn.editor-actor-frame-tests.log')
        assert not read('rejected/memcheck-isa/qualification.json')['passed']
        assert b'Unrecognised instruction' in archive.read(
            'rejected/memcheck-isa/memcheck-rgn.editor-frame-recording-tests.log')
        tool = read('tool/qualification.json')
        assert tool['passed'] and all(s['exit'] == 0 for s in tool['stages'])
        assert b'valgrind-3.27.1' in archive.read('tool/version.log')
        assert tool['official_sha1'] == '0b113f5c80d34743195b78651c2520901ba630cf'
        for target in ['rgn.editor-actor-frame-tests', 'rgn.editor-frame-recording-tests']:
            key = target + '_sha256'
            assert memory[key] == read('rejected/memcheck-isa/qualification.json')[key]
        for phase in ['fixture', 'enum']:
            assert not read('rejected/' + phase + '/regression.json')['passed']
        identity = read('native-sdk-identity.json')
        inherited = read('inherited/native-final-links.json')
        assert inherited['passed'] and len(inherited['rows']) == 21
        assert inherited['native_archive_sha256'] == identity['linux']['sha256']
        assert all(row['identical_to_qualified_reference_and_candidate']
                   and row['inherited_original_absolute_contract'] for row in inherited['rows'])
        for platform in ['windows', 'linux']:
            assert identity[platform]['identical_to_qualified_sdk']
            assert identity[platform]['sha256'] == read('inherited/archive-' + platform + '.json')['archives']['candidate']
            runtime = read('runtime/' + platform + '.json')['actor_frame_publication']
            assert runtime['ledger_enabled'] and runtime['maximum_workspace_bytes'] == 65536
            assert 0 < runtime['staging_bytes'] <= runtime['admitted_bytes'] <= 65536
            assert runtime['committed_frames'] == 6 and runtime['maximum_trail_points'] == 3
            if args.current:
                build = 'build/Windows/editor' if platform == 'windows' else 'build/Linux/editor-headless'
                assert digest((root / build / 'native/librgn_native.a').read_bytes()) == identity[platform]['sha256']
        for direction in ['forward', 'reverse']:
            data = read('visual-inputs/' + direction + '.json')
            assert data['navigation'] == 'succeeded' and data['verdict'] == 'unverified'
            assert len(data['agents']) == 2 and all(actor['terminal_observed']
                and not actor['body_failed'] and not actor['first_failure'] for actor in data['agents'])
            publication = data['actor_frame_publication']
            assert publication['workspace_present'] and not publication['ledger_enabled']
            assert publication['admitted_bytes'] is None
            assert publication['committed_frames'] == data['steps']
            assert all(len(actor['trail']) == data['steps'] + 1 for actor in data['agents'])
            before = read('historical/' + direction + '.json')
            # Only measured timings and the independently proved metadata
            # extension differ. All other JSON facts, including every trace
            # coordinate and physical refusal, remain exactly compared.
            assert before['scene']['editor_schema'] == 7 and data['scene']['editor_schema'] == 8
            assert data['scene'].pop('maximum_trail_points') == 10000
            assert data['scene'].pop('publication_workspace_bytes') == 0
            data.pop('actor_frame_publication')
            for report in [before, data]:
                report['scene'].pop('editor_schema')
                for key in ['build_ms', 'last_audit_ms', 'last_step_ms', 'ground_stages_ns', 'build_phases_ms']:
                    report.pop(key, None)
                for actor in report['agents']:
                    actor.pop('query_ms')
            assert before == data, direction
    assert digest((base / 'studio-replays.png').read_bytes()) == proof['visual_sha256']
    print('Publication corporelle Studio vérifiée ; continuation native et neuf refus Ground restent ouverts.')


if __name__ == '__main__':
    main()
