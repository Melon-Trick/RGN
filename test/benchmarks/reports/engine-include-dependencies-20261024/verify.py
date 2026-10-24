"""Verify Engine dependency cleanup and its exact configured scope."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / 'qualification.json').read_text())
    assert q['passed'] and len(q['categories']) == 4
    archive = folder / 'evidence.zip'
    assert digest(archive.read_bytes()) == q['evidence_sha256']
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read('manifest.json'))
        assert set(z.namelist()) == set(manifest) | {'manifest.json'}
        for name, row in manifest.items():
            data = z.read(name)
            assert digest(data) == row['sha256'] and len(data) == row['bytes'], name
        for source, header in zip(q['sources'], ['cstddef', 'memory', 'cstddef']):
            before = z.read('sources/before/' + source)
            after = z.read('sources/after/' + source)
            line = ('#include <' + header + '>\n').encode()
            assert before.count(line) == 1 and before.replace(line, b'') == after
        initial = json.loads(z.read('runs/before-review/receipt.json'))
        assert len(initial) == 3 and all(row['exit'] == 1 for row in initial)
        for i in range(3):
            log = z.read('runs/before-review/' + str(i) + '.log')
            errors = re.findall(rb'^.+?:\d+:\d+: error:.*$', log, re.MULTILINE)
            assert len(errors) == 1 and b'misc-include-cleaner' in errors[0]
        review = json.loads(z.read('runs/configured-review/qualification.json'))
        assert review['passed'] and review['files'] == review['recipes'] == 84 and not review['source_changed']
        assert len(review['rows']) == 84 and all(row['exit'] == 0 for row in review['rows'])
        recipes = json.loads(z.read('configured-recipes.json'))
        assert len(recipes) == 84
        actual = {row['source'] for row in review['rows']}
        assert len(actual) == 84
        assert {entry['file'].split('/native/')[1] for entry in recipes} == {s.removeprefix('native/') for s in actual}
        snapshot = json.loads(z.read('runs/configured-review/source-manifest.json'))
        assert digest(z.read('clang-tidy.yaml')) == snapshot['.clang-tidy']
        for system in ['windows', 'linux']:
            before = json.loads(z.read('runs/before-identity-' + system + '.json'))
            after = json.loads(z.read('runs/after-identity-' + system + '.json'))
            assert len(before) == len(after) == 86 and before[:85] == after[:85]
            assert {row['source'] for row in before[:84]} == actual
            assert before[84]['binary'] == 'native/librgn_native.a'
            if system == 'linux':
                assert before == after
        assert len(q['feedback']) == 4
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count == 6
        if args.check_source:
            root = folder.parents[3]
            for source in q['sources']:
                assert (root / source).read_bytes().replace(b'\r\n', b'\n') == z.read('sources/after/' + source)
    print('Verified four categories:three unused dependencies removed;84 Engine reviews;168 objects/two archives identical;24 consumer executions.')


if __name__ == '__main__':
    main()
