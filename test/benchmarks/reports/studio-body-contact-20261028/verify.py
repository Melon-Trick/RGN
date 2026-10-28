"""Verify scoped body-contact evidence without turning historical refusals into passes."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def stable(value):
    if isinstance(value, dict):
        return {k: stable(v) for k, v in value.items() if not k.endswith(('_ms', '_ns', 'Ms'))}
    if isinstance(value, list):
        return [stable(v) for v in value]
    return value


def verify(check_source):
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    q = json.loads((folder / 'qualification.json').read_text())
    cleanup = json.loads((folder / 'cleanup.json').read_text(encoding='utf-8-sig'))
    assert cleanup['evidence_sha256'] == q['archive_sha256']
    assert cleanup['restored_original_files'] == 57 and cleanup['configured_builds_retained']
    assert sha((folder / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    with tarfile.open(folder / 'evidence.tar.xz', 'r:xz') as archive:
        payload = {member.name: archive.extractfile(member).read() for member in archive}
    manifest = json.loads(payload['MANIFEST.json'])
    assert set(payload) == set(manifest) | {'MANIFEST.json'}
    for name, entry in manifest.items():
        assert len(payload[name]) == entry['bytes'] and sha(payload[name]) == entry['sha256'], name
    assert sum(e['bytes'] for e in manifest.values()) == q['raw_bytes']

    def receipt(items, prefix, passed, expected):
        names = [n for n in items if n.startswith(prefix) and n.endswith('/regression.json')]
        assert len(names) == 1, names
        name = names[0]
        data = json.loads(items[name])
        assert data['passed'] == passed and not data['selection']['java'] and not data['selection']['python']
        tests = ET.fromstring(items[name.rsplit('/', 1)[0] + '/tests.xml'])
        cases = list(tests.iter('testcase'))
        assert {case.get('name') for case in cases} == expected
        assert not any(case.find('skipped') is not None for case in cases)
        if passed:
            assert not any(case.find('failure') is not None or case.find('error') is not None for case in cases)
        return items[name.rsplit('/', 1)[0] + '/tests.log']

    single = {'rgn.editor-body-contact'}
    pair = single | {'rgn.editor-ground-support'}
    receipt(payload, 'owner/windows-final/', True, pair)
    receipt(payload, 'owner/windows-reviewed/', True, single)
    before = receipt(payload, 'owner/windows-final-regression-before/', False, single)
    assert b'unknown body kind must be refused' in before
    consumer = receipt(payload, 'owner/windows/', False, pair | {'rgn.editor-reports'})
    baseline = receipt(payload, 'owner/windows-baseline-rebuilt/', False, {'rgn.editor-reports'})
    assert b'terminal curvature must not invalidate' in consumer and b'terminal curvature must not invalidate' in baseline
    build_name = next(n for n in payload if n.startswith('owner/windows-baseline-rebuilt/') and n.endswith('/build.log'))
    assert b'Building CXX object' in payload[build_name] and b'body_audit.cpp.obj' in payload[build_name]
    assert not json.loads(payload['owner/baseline-replay-first-attempt.json'])['usable']
    assert all(x['exit'] == 0 for x in json.loads(payload['owner/review-final.json']).values())
    assert json.loads(payload['owner/native-reference.json']) == json.loads(payload['owner/native-after.json'])

    for label, expected in [('linux', pair), ('linux-reviewed', single)]:
        with tarfile.open(fileobj=io.BytesIO(payload['owner/' + label + '/evidence.tar.xz']), mode='r:xz') as archive:
            data = {m.name.removeprefix('./'): archive.extractfile(m).read() for m in archive if m.isfile()}
        receipt(data, 'development/', True, expected)
        assert data['exit'].strip() == b'0'
        assert b'body_contact_geometry=48 relative_pairs=96' in data['native-output.log']
        assert b'body_contact_invalid_kind=3' in data['native-output.log']
        if label == 'linux':
            assert b'variants=72 retained=0' in data['native-output.log']
    assert b'body_contact_geometry=48 relative_pairs=96' in payload['owner/windows-native-output.log']
    assert b'body_contact_invalid_kind=3' in payload['owner/windows-native-output.log']
    outputs = []
    for label in ['windows-consumer-failure', 'windows-baseline-consumer']:
        with tarfile.open(fileobj=io.BytesIO(payload['owner/' + label + '.tar.xz']), mode='r:xz') as archive:
            entries = json.loads(payload['owner/' + label + '-manifest.json'])
            assert set(archive.getnames()) == set(entries)
            data = {}
            for name, entry in entries.items():
                raw = archive.extractfile(name).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
                data[name] = json.loads(raw)
            outputs.append(data)
    assert stable(outputs[0]) == stable(outputs[1]) and len(outputs[0]) == 30
    assert sum('verdict' in d and 'physics' in d for d in outputs[0].values()) == 22
    refused = outputs[0]['recast-1-0-0.json']
    assert refused['steps'] == 1800 and refused['navigation'] == 'incomplete'
    assert refused['agents'][0]['first_failure'] is None
    for name, digest in q['source_sha256'].items():
        assert sha(payload['source/' + name]) == digest
        if check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    print('Body contacts: two scoped contracts/OS and final single replays; historical refusal retained')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
