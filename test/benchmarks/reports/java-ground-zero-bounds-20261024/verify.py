"""Verify retained Ground Java/catalogue bounds evidence without extraction."""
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
        'reference.json', 'source-qualification.json', 'schema-review.json',
        'before/config/navigation.schema.json', 'after/config/navigation.schema.json',
    }
    wanted |= {str(Path(value).with_name('java.log')).replace('\\', '/')
               for key, value in selected.items() if key.startswith(('red-', 'qualified-'))}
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
    reference, source = load('reference.json'), load('source-qualification.json')
    assert source['passed'] and reference['commit'] == source['reference_commit'] == qualification['reference_commit']
    assert source['source_manifest'] == qualification['source_manifest']
    for name, digest in source['source_manifest'].items():
        assert observed['after/' + name] == digest
    for system in ['windows', 'linux']:
        for role in ['red', 'qualified']:
            name = selected[role + '-' + system]
            result = load(name)
            assert result['tests'] == 7 and result['passed'] == (role == 'qualified')
            java = next(stage for stage in result['stages'] if stage['name'] == 'java')
            assert java['passed'] == (role == 'qualified')
            log = evidence[str(Path(name).with_name('java.log')).replace('\\', '/')]
            expected = f"58 constructor/transport cases, {14 if role == 'red' else 0} failures".encode()
            assert expected in log
            if role == 'qualified':
                assert b'48 standalone builds, 48 Engine publications, 96 route directions' in log
                assert {'check', 'nativeTest', 'build', 'verifyPublication'} <= set(java['command'])
        native = load(selected['native-' + system])
        assert native['passed'] and native['exit'] == 0
        assert native['builds'] == 48 and native['route_directions'] == 96
        assert native['sdk_sha256'] == reference['native_binaries'][system]['librgn_native.a']
    old, new = load('before/config/navigation.schema.json'), load('after/config/navigation.schema.json')
    assert old['schemaVersion'] == new['schemaVersion']
    differences = [(a['key'], [key for key in a if a[key] != b[key]])
                   for a, b in zip(old['values'], new['values']) if a != b]
    assert len(old['values']) == len(new['values']) and differences == [
        ('ground.polygonization.maximumEdgeLength', ['minimum']),
        ('ground.polygonization.maximumEdgeError', ['minimum'])]
    assert all(value['minimum'] == 0 for value in new['values']
               if value['key'] in {row[0] for row in differences})
    assert load('schema-review.json')['passed']
    assert observed['before/config/navigation.schema.json'] == reference['schema_sha256']
    assert source['native_binaries_unchanged'] == reference['native_binaries']
    if args.check_source:
        root = folder.parents[3]
        for name, digest in {**source['source_manifest'], **reference['public_headers'],
                             source['java_defaults_path']: source['java_defaults_sha256']}.items():
            assert sha((root / name).read_bytes()) == digest, name
        for system, tree in [('windows', 'Windows/editor'), ('linux', 'Linux/editor-headless')]:
            for name, digest in reference['native_binaries'][system].items():
                assert sha((root / 'build' / tree / 'native' / name).read_bytes()) == digest
    print(f'Verified {len(observed)} files,58 cases/OS,48 native builds and48 '
          'FFM builds/48 Engine publications/96 route directions per OS; two catalog minima only.')


if __name__ == '__main__':
    main()
