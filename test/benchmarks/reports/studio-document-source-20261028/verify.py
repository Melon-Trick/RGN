"""Verify document provenance, scoped consumers and bounded evidence retention."""
import argparse
import hashlib
import io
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
    cleanup = json.loads((folder / 'cleanup.json').read_text())
    assert cleanup['evidence_sha256'] == q['archive_sha256']
    assert cleanup['raw_platform_outputs_retired_bytes'] == 564272359
    assert cleanup['configured_builds_retained'] and cleanup['linux_preexisting_outputs_restored']
    assert sha((folder / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    with tarfile.open(folder / 'evidence.tar.xz', 'r:xz') as archive:
        # Materialize only the compact outer evidence once; nested raw outputs
        # remain streamed below. Avoid repeated decompression on random seeks.
        payloads = {member.name: archive.extractfile(member).read() for member in archive}
        def read(name):
            return payloads[name]
        manifest = json.loads(read('MANIFEST.json'))
        assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            assert len(read(name)) == entry['bytes'] and sha(read(name)) == entry['sha256'], name
        assert sum(x['bytes'] for x in manifest.values()) == q['raw_bytes']
        common = {'rgn.editor-action-continuation', 'rgn.editor-scene-edit', 'rgn.editor-jobs',
                  'rgn.editor-intent-step', 'rgn.editor-intent-step-stopping'}
        for label, name in q['receipts'].items():
            r = json.loads(read(name))
            expected = {'rgn.editor-action-continuation'} if label in {'windows-before', 'windows-final', 'windows-formatted-final'} else common | ({'rgn.editor-input'} if label == 'windows' else set())
            assert not r['selection']['java'] and not r['selection']['python']
            cases = list(ET.fromstring(read(name.rsplit('/', 1)[0] + '/tests.xml')).iter('testcase'))
            assert {case.get('name') for case in cases} == expected
            assert all(case.find('skipped') is None for case in cases)
            assert r['passed'] == (label != 'windows-before')
            assert all((case.find('failure') is not None) == (label == 'windows-before') for case in cases)
            if label != 'windows-before':
                assert all(stage['passed'] for stage in r['stages'])
        assert b'distinct documents with equal revisions' in read(q['receipts']['windows-before'].rsplit('/', 1)[0] + '/tests.log')
        for name in ['owner/windows-formatted-native-output.log', 'owner/linux/native-output.log']:
            output = read(name).decode('utf-8-sig')
            assert 'document_source_independent=1 copies=2 foreign_requests=2' in output
            assert 'document_source_continuation=1 lifetime=1 failed_report=1' in output
            assert output.count('source_replaced=1 observation_advanced=1 action_engaged=1 action_completed=1 arrival=1') == 4
            assert output.count('document_source_mutation=geometry refused=1 observation_preserved=1 explicit_reset_arrival=1') == 4
            assert output.count('document_source_mutation=body refused=1 observation_preserved=1 explicit_reset_arrival=1') == 4
        for name in ['owner/windows-native-output.log', 'owner/linux/native-output.log']:
            assert read(name).count(b'exact_frame_equivalence=1') == 16
        assert b'application_fresh_publication=2 stale_refusal=2 foreign_source_refusal=2 arrivals=6' in read('owner/windows-native-output.log')
        assert not any(json.loads(read('owner/review-final.json')).values())
        baseline = read('owner/baseline-expanded-header.log')
        assert b'43 padding bytes' in baseline and b"initializer for member 'dynamics' is redundant" in baseline
        assert baseline.count(b'error:') == 2
        assert read('owner/memory/exit').strip() == b'0'
        memory = read('owner/memory/memory.log')
        assert b'ERROR SUMMARY: 0 errors' in memory and b'in use at exit: 0 bytes in 0 blocks' in memory
        assert json.loads(read('owner/native-before.json')) == json.loads(read('owner/native-after.json'))
        assert json.loads(read('owner/linux/exit.json')) == {'development': 0}
        assert json.loads(read('owner/linux/preserved-outputs.json'))
        containers = {}
        for label, name in q['output_archives'].items():
            nested = tarfile.open(fileobj=io.BytesIO(read(name)), mode='r:xz')
            entries = json.load(nested.extractfile('MANIFEST.json'))
            assert set(nested.getnames()) == set(entries) | {'MANIFEST.json'}
            for filename, entry in entries.items():
                member = nested.getmember(filename)
                assert member.size == entry['bytes']
                assert hashlib.file_digest(nested.extractfile(filename), 'sha256').hexdigest() == entry['sha256']
            containers[label] = nested
        reference = root / q['guide_reference']
        guides = json.loads(read('owner/guide-comparison.json'))
        with tarfile.open(reference, 'r:xz') as old:
            for platform in ['windows', 'linux']:
                data = containers['windows-final' if platform == 'windows' else 'linux']
                for scene in ['ladder-loading-dock', 'parkour-islands']:
                    for direction in ['forward', 'reverse']:
                        name = f'action-continuation-tests/{scene}-{direction}.json'
                        report = json.load(data.extractfile(name))
                        prior = json.load(old.extractfile('outputs/' + platform + '/' + name))
                        actual = [a['action_guides'] for a in report['agents']]
                        assert actual == [a['action_guides'] for a in prior['agents']]
                        assert sha(json.dumps(actual).encode()) == guides[platform + '/' + name]
                        for mutation in ['geometry', 'body']:
                            item = json.load(data.extractfile(f'action-continuation-tests/{scene}-{direction}-{mutation}.json'))
                            assert item['navigation'] == 'succeeded' and item['physics'] == 'not_simulated'
                            assert item['verdict'] == 'unverified'
        for nested in containers.values():
            nested.close()
        for name, expected in q['source_sha256'].items():
            assert sha(read('source/' + name).replace(b'\r\n', b'\n')) == expected
    if check_source:
        for name, expected in q['source_sha256'].items():
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    print('Document source: retained failure, six/five scoped contracts, twelve journeys/OS and source pins verified')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
