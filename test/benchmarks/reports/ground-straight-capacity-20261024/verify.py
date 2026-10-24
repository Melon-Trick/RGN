"""Verify retained straight-path capacity evidence without extracting files."""
from pathlib import Path
import argparse, hashlib, io, json, tarfile, zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / 'manifest.json').read_text())
    qualification = json.loads((folder / 'qualification.json').read_text())
    for name, expected in manifest['files'].items():
        assert digest((folder / name).read_bytes()) == expected, name
    selected = qualification['selected']
    wanted = {'reference.json', 'source-qualification.json', 'regression-preservation.json',
              *selected.values()}
    for key in ['ports-windows', 'ports-linux', 'java-red-windows', 'java-red-linux']:
        wanted.add(str(Path(selected[key]).with_name('java.log')).replace('\\', '/'))
    for role in ['red-final', 'verified']:
        for system in ['windows', 'linux']:
            wanted.add(str(Path(selected[role + '-' + system]).with_name('contracts.log')).replace('\\', '/'))
        wanted.add(str(Path(selected[role + '-linux']).with_name('memory.log')).replace('\\', '/'))
    observed, retained = {}, {}
    with zipfile.ZipFile(folder / 'evidence.zip') as zipped:
        assert zipped.namelist() == ['evidence.tar.xz']
        with tarfile.open(fileobj=io.BytesIO(zipped.read('evidence.tar.xz')), mode='r|xz') as archive:
            for member in archive:
                assert member.isfile() and member.name not in observed
                data = archive.extractfile(member).read()
                observed[member.name] = digest(data)
                if member.name in wanted:
                    retained[member.name] = data
    assert observed == manifest['archive_members'] and set(retained) == wanted
    load = lambda name: json.loads(retained[name])
    source, reference = load('source-qualification.json'), load('reference.json')
    assert qualification['passed'] and source['passed']
    assert source['reference_commit'] == reference['commit'] == qualification['reference_commit']
    assert source['source_manifest'] == qualification['source_manifest']
    assert source['native_binaries_fully_requalified'] and source['native_archives_preserved_after_review']
    for name, expected in source['source_manifest'].items():
        assert observed['after/' + name] == expected
    assert load('regression-preservation.json')['passed']
    for system, tree in [('windows', 'Windows/editor'), ('linux', 'Linux/editor-headless')]:
        for key, count in [('native', 19), ('ports', 5)]:
            result = load(selected[key + '-' + system])
            assert result['passed'] and result['tests'] == count
            assert all(stage['passed'] for stage in result['stages'])
        assert source['transport_campaigns'][system] == selected['ports-' + system]
        java = load(selected['ports-' + system])
        stage = next(row for row in java['stages'] if row['name'] == 'java')
        assert {'check', 'nativeTest', 'build', 'verifyPublication'} <= set(stage['command'])
        log_name = str(Path(selected['ports-' + system]).with_name('java.log')).replace('\\', '/')
        assert b'12 exact routes, 24 genuine refusals' in retained[log_name]
        assert b'48 standalone builds, 48 Engine publications, 96 route directions' in retained[log_name]
        red_java = load(selected['java-red-' + system])
        assert not red_java['passed']
        red_log = retained[str(Path(selected['java-red-' + system]).with_name('java.log')).replace('\\', '/')]
        assert b'ground straight-path point budget exhausted' in red_log and b'JavaGroundStraightCapacityTest.run' in red_log
        for role in ['red-final', 'verified']:
            probe = load(selected[role + '-' + system])
            assert probe['expected_role_verified']
            assert probe['fixture_sha256'] == source['source_manifest']['native/tests/ground_straight_capacity_tests.cpp']
            contract = next(row for row in probe['rows'] if row['name'] == 'contracts')
            assert contract['exit'] == (1 if role == 'red-final' else 0)
            expected_sdk = reference['native_archives'][system] if role == 'red-final' else source['native_binaries'][f'build/{tree}/native/librgn_native.a']
            assert probe['sdk_sha256'] == expected_sdk
        good = retained[str(Path(selected['verified-' + system]).with_name('contracts.log')).replace('\\', '/')]
        assert b'guarded straight-path replays: 912' in good and b'12 exact routes, 24 genuine refusals' in good
    red_memory = str(Path(selected['red-final-linux']).with_name('memory.log')).replace('\\', '/')
    good_memory = str(Path(selected['verified-linux']).with_name('memory.log')).replace('\\', '/')
    assert b'Invalid write' in retained[red_memory]
    assert b'ERROR SUMMARY: 0 errors' in retained[good_memory]
    memory = load(selected['memory'])
    assert memory['passed'] and all(row['exit'] == 0 for row in memory['rows'])
    assert all(row['exit'] == 0 for row in load(selected['review']))
    corpus = load(selected['corpus'])
    assert len(corpus) == 6 and sum(row['pairs'] for row in corpus) == 208
    assert all(not row['collisions'] and not row['unreviewed_differences'] and row['stdout_identical'] for row in corpus)
    benchmark = load(selected['benchmarks'])
    assert benchmark['passed'] and len(benchmark['rows']) == 21 and not benchmark['failures']
    assert all(row['timing']['passed'] and row['timing']['verdict'] == 'passed' for row in benchmark.get('benchmarks', {}).values())
    if args.check_source:
        root = folder.parents[3]
        paths = {**source['source_manifest'], **reference['public_headers'],
                 **source['defaults'], **source['native_binaries'],
                 'config/navigation.schema.json': source['schema_sha256']}
        for name, expected in paths.items():
            assert digest((root / name).read_bytes()) == expected, name
    print(f'Verified {len(observed)} retained files:48 CTests,912 guarded replays/OS,12 exact routes/24 true refusals per native/FFM port/OS, memory,208 corpus pairs,21 protected benchmarks. Global remaining stays open.')


if __name__ == '__main__':
    main()
