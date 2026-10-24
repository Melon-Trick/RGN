"""Verify retained private mesh-retirement evidence without extracting it."""
from pathlib import Path
import argparse
import hashlib
import io
import json
import tarfile
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / 'manifest.json').read_text(encoding='utf-8'))
    qualification = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
    assert qualification['passed']
    for name, digest in manifest['files'].items():
        assert sha((folder / name).read_bytes()) == digest, name
    selected = qualification['selected']
    wanted = set(selected.values()) | {
        'source-qualification.json', 'discovery.json', 'discovery-before.log',
        'discovery-after.log', 'footprint.json',
        'memory/ground-mesh-coordinates.log', 'memory/ground-build-configuration.log',
    }
    evidence, observed = {}, {}
    with zipfile.ZipFile(folder / 'evidence.zip') as outer:
        assert outer.namelist() == ['evidence.tar.xz']
        with tarfile.open(fileobj=io.BytesIO(outer.read('evidence.tar.xz')), mode='r|xz') as archive:
            for member in archive:
                assert member.isfile() and member.name not in observed
                data = archive.extractfile(member).read()
                observed[member.name] = sha(data)
                if member.name in wanted:
                    evidence[member.name] = data
    assert observed == manifest['archive_members'] and set(evidence) == wanted
    load = lambda name: json.loads(evidence[name])
    source = load('source-qualification.json')
    assert source['reference_commit'] == qualification['reference_commit']
    assert source['source_manifest'] == qualification['source_manifest']
    assert source['source_lines_retired'] == qualification['source_lines_retired'] == 478
    assert len(source['deleted_sources']) == 2
    assert sum(name.endswith('.h') for name in source['public_files_and_schema']) == 193
    for name, digest in source['source_manifest'].items():
        assert observed['after/' + name] == digest
    assert evidence['discovery-before.log'] and not evidence['discovery-after.log']
    for system in ['windows', 'linux']:
        for role, count in [('after', 18), ('ports-qualified', 5)]:
            d = load(selected[role + '-' + system])
            assert d['passed'] and d['tests'] == count
            if role == 'ports-qualified':
                java = next(stage for stage in d['stages'] if stage['name'] == 'java')
                assert java['passed'] and java['exit_code'] == 0
                assert {'check', 'nativeTest', 'build', 'verifyPublication'} <= set(java['command'])
        d = load(selected['archive-' + system])
        assert d['passed'] and d['surviving_member_count'] == 426
        assert not d['modified_surviving_members'] and not d['added_members']
        before, after = d['archives']['before'], d['archives']['after']
        assert before['sha256'] == source['reference_archives'][system]
        assert len(before['members']) == 428 and len(after['members']) == 426
        assert all(before['members'][name] == value for name, value in after['members'].items())
        assert set(before['members']) - set(after['members']) == set(d['removed_members'])
        assert len(d['defined_symbol_delta']['removed']) == 3 and not d['defined_symbol_delta']['added']
        timer = load(selected['timer-layout-' + system])
        values = timer['rows'][0]['values']
        assert timer['passed'] and values == timer['rows'][1]['values']
        assert sum('_size=' in value for value in values) == 12
        assert sum(value.startswith('RGN_') for value in values) == 22
        assert 'RGN_GROUND_BUILD_MAX_TIMERS=28' in values
        tool = load(selected['simulator-' + system])
        assert len(tool) == 3 and all(row['exit'] == 0 for row in tool)
    benchmark = load(selected['benchmarks'])
    assert benchmark['passed'] and len(benchmark['rows']) == 21
    assert all(row['identical'] and row['binaries']['before'] == row['binaries']['after']
               for row in benchmark['rows'])
    memory = load(selected['memory'])
    assert memory['passed'] and len(memory['rows']) == 2
    for row in memory['rows']:
        assert row['exit'] == 0 and row['all_freed'] and row['no_errors']
        log = evidence['memory/' + row['test'] + '.log']
        assert b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed' in log
    if args.check_source:
        root = folder.parents[3]
        for name, digest in {**source['source_manifest'], **source['public_files_and_schema']}.items():
            assert sha((root / name).read_bytes()) == digest, name
        assert all(not (root / name).exists() for name in source['deleted_sources'])
    print(f'Verified {len(observed)} retained files,478 lines retired,426 identical '
          'surviving SDK members per OS,46 contracts and21 identical benchmark executables.')


if __name__ == '__main__':
    main()
