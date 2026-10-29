"""Read-only verification of resource ownership evidence; no rebuild/replay."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
root = report.parents[3]
q = json.loads((report / 'qualification.json').read_text())
sha = lambda data: hashlib.sha256(data).hexdigest()
assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']

def verify_manifest(t):
    manifest = json.load(t.extractfile('MANIFEST.json'))
    for name, expected in manifest.items():
        data = t.extractfile(name).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name

def receipt(t, prefix, count):
    names = [n for n in t.getnames() if n.startswith(prefix) and n.endswith('/regression.json')]
    assert len(names) == 1, names
    data = json.load(t.extractfile(names[0]))
    assert data['passed'] and len(data['selection']['tests']) == count
    assert data['selection']['java'] is False
    assert all(stage['passed'] for stage in data['stages'])
    return data

with tarfile.open(report / 'evidence.tar.xz') as t:
    verify_manifest(t)
    nested = {}
    for name in ['linux-aborted-evidence.tar.xz', 'linux-evidence.tar.xz', 'linux-final-evidence.tar.xz']:
        archive = tarfile.open(fileobj=io.BytesIO(t.extractfile('owner/' + name).read()))
        verify_manifest(archive)
        nested['owner/' + name] = archive
    receipt(t, 'owner/windows-final/', 9)
    receipt(t, 'owner/windows-runtime-final/', 1)
    scopes = receipt(t, 'owner/scopes-owned/', 0)
    assert scopes['python_tests'] == ['test_development_scopes.py']
    linux = nested['owner/linux-evidence.tar.xz']
    final = nested['owner/linux-final-evidence.tar.xz']
    receipt(linux, 'development/', 9)
    receipt(final, 'development/', 1)
    initial = json.load(linux.extractfile('results.json'))
    latest = json.load(final.extractfile('results.json'))
    for key in ['0-strict', '0-cognitive', '1-strict', '1-cognitive']:
        assert latest['stages'][key]['exit'] == 0
    for key in ['2-strict', '2-cognitive', '3-strict', '3-cognitive']:
        assert initial['stages'][key]['exit'] == 0
    assert initial['stages']['1-strict']['exit'] == 1  # Retained fixture lint finding.
    assert initial['raw_bytes'] == 79000471 and initial['raw_bytes'] > 67108864
    assert latest['raw_bytes'] < 67108864
    assert initial['tools_before'] == initial['tools_after'] == latest['tools_before'] == latest['tools_after']
    assert json.load(t.extractfile('owner/studio-redirect.json'))['metadata_restored']
    assert json.load(t.extractfile('owner/probe.json'))['original']['exit'] == 1
    assert json.load(t.extractfile('owner/probe-final.json'))['original']['exit'] == 0
    assert b'remaining_world_retains_factory=0' in t.extractfile('owner/original.log').read()
    assert b'remaining_world_retains_factory=1' in t.extractfile('owner/final-original.log').read()
    diagnostic = t.extractfile('owner/configuration-original.log').read()
    assert b'scenario_still_valid=1 completed=1,1' in diagnostic and b'acceleration_ratio=4' in diagnostic
    assert json.load(t.extractfile('owner/configuration.json'))['original']['exit'] == 1
    for name, expected in q['source_sha256_lf'].items():
        data = t.extractfile('owner/source/' + name).read()
        assert sha(data) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, expected in q['cache_files'].items():
        if 'archive_name' in expected:
            data = t.extractfile(expected['archive_name']).read()
        else:
            alias = expected['alias']
            data = nested[alias['archive']].extractfile(alias['member']).read().replace(b'\r\n', b'\n')
            if alias['newline'] == 'crlf':
                data = data.replace(b'\n', b'\r\n')
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
    for archive in nested.values():
        archive.close()
print('Verified targeted tests/reviews, original failure, final ownership and retained configuration defect.')
