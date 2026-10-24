"""Verify the retained Ground value/catalogue parity qualification."""
from pathlib import Path
import argparse, hashlib, io, json, tarfile, zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / 'manifest.json').read_text())
    qualified = json.loads((folder / 'qualification.json').read_text())
    for name, expected in manifest['files'].items():
        assert sha((folder / name).read_bytes()) == expected, name
    selected = qualified['selected']
    wanted = {'reference.json', 'source-qualification.json', 'schema-review.json', *selected.values()}
    for system in ['windows', 'linux']:
        for role in ['red', 'qualified', 'python-red', 'python-qualified']:
            suffix = 'python.log' if role.startswith('python') else 'java.log'
            wanted.add(str(Path(selected[role + '-' + system]).with_name(suffix)).replace('\\', '/'))
    retained, observed = {}, {}
    with zipfile.ZipFile(folder / 'evidence.zip') as zipped:
        assert zipped.namelist() == ['evidence.tar.xz']
        with tarfile.open(fileobj=io.BytesIO(zipped.read('evidence.tar.xz')), mode='r|xz') as archive:
            for member in archive:
                assert member.isfile() and member.name not in observed
                data = archive.extractfile(member).read()
                observed[member.name] = sha(data)
                if member.name in wanted:
                    retained[member.name] = data
    assert observed == manifest['archive_members'] and set(retained) == wanted
    load = lambda name: json.loads(retained[name])
    reference, source = load('reference.json'), load('source-qualification.json')
    assert qualified['passed'] and source['passed']
    assert reference['commit'] == qualified['reference_commit'] == source['reference_commit']
    assert qualified['source_manifest'] == source['source_manifest']
    assert source['native_binaries_unchanged'] == reference['native_binaries']
    assert source['generated_defaults_unchanged'] == reference['generated_defaults_and_baseline']
    for name, expected in source['source_manifest'].items():
        assert observed['after/' + name] == expected
    schema = load('schema-review.json')
    assert schema['passed'] and schema['defaults_and_identities_unchanged'] and len(schema['changed_entries']) == 2
    for system in ['windows', 'linux']:
        for role in ['red', 'qualified']:
            report = load(selected[role + '-' + system])
            assert report['tests'] == 7 and report['passed'] == (role == 'qualified')
            java = next(row for row in report['stages'] if row['name'] == 'java')
            assert java['passed'] == (role == 'qualified')
            log = retained[str(Path(selected[role + '-' + system]).with_name('java.log')).replace('\\', '/')]
            assert f"Ground mathematical bounds: 51 cases, {6 if role == 'red' else 0} failures".encode() in log
            if role == 'qualified':
                assert {'check', 'nativeTest', 'build', 'verifyPublication'} <= set(java['command'])
                assert b'24 builds, 48 route directions, 6 native refusals, 6 Engine publications, 24 transports, 48 genuine output refusals' in log
                assert b'12 exact routes, 24 genuine refusals' in log
                assert b'48 standalone builds, 48 Engine publications, 96 route directions' in log
        for role in ['python-red', 'python-qualified']:
            report = load(selected[role + '-' + system])
            assert report['passed'] == (role == 'python-qualified')
            log = retained[str(Path(selected[role + '-' + system]).with_name('python.log')).replace('\\', '/')]
            assert b'Ran 208 tests' in log
            skips = qualified['python_skips_by_os'][system]
            assert (f'OK (skipped={skips})'.encode() in log) == (role == 'python-qualified')
            if role == 'python-red':
                assert f'FAILED (failures=16, errors=2, skipped={skips})'.encode() in log
        for role in ['red', 'qualified']:
            probe = load(selected['native-' + role + '-' + system])
            assert probe['passed'] == (role == 'qualified') and probe['exit'] == 0
            assert probe['sdk_sha256'] == reference['native_binaries'][system]['librgn_native.a']
            assert sum(probe['checks'].values()) == (1 if role == 'red' else 3)
    if args.check_source:
        root = folder.parents[3]
        for name, expected in {**source['source_manifest'], **reference['public_headers'],
                               **reference['generated_defaults_and_baseline']}.items():
            assert sha((root / name).read_bytes()) == expected, name
        for system, tree in [('windows', 'Windows/editor'), ('linux', 'Linux/editor-headless')]:
            for name, expected in reference['native_binaries'][system].items():
                assert sha((root / 'build' / tree / 'native' / name).read_bytes()) == expected
    print(f'Verified {len(observed)} retained files:51 Java cases/OS,14 final CTests,208 Python tests/OS (4 Windows/3 Linux skips),24 native builds/48 routes/48 true output refusals per OS; native SDK/defaults unchanged. Global remaining open.')


if __name__ == '__main__':
    main()
