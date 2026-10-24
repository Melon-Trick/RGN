"""Verify the callback format repair without implying a behavior change."""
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
    assert q['passed'] and len(q['categories']) == 3
    archive = folder / 'evidence.zip'
    assert digest(archive.read_bytes()) == q['evidence_sha256']
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read('manifest.json'))
        assert set(z.namelist()) == set(manifest) | {'manifest.json'}
        for name, row in manifest.items():
            data = z.read(name)
            assert digest(data) == row['sha256'] and len(data) == row['bytes'], name
        pattern = r'"(?:\\.|[^"\\])*"|\S'
        assert re.findall(pattern, z.read('before.cpp').decode()) == re.findall(pattern, z.read('after.cpp').decode())
        assert json.loads(z.read('before-format.json'))['exit'] != 0
        assert json.loads(z.read('after-format.json'))['exit'] == 0
        assert b'code should be clang-formatted' in z.read('before-format.log')
        for role in ['before', 'after']:
            assert json.loads(z.read(role + '-review.json'))['exit'] == 0
        for system in ['windows', 'linux']:
            a = json.loads(z.read('before-' + system + '-identity.json'))
            b = json.loads(z.read('after-' + system + '-identity.json'))
            assert a[:2] == b[:2]
            if system == 'linux':
                assert a == b
        assert len(q['feedback']) == 4
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count == 4
        if args.check_source:
            assert (folder.parents[3] / q['source']).read_bytes().replace(b'\r\n', b'\n') == z.read('after.cpp')
    print('Verified three categories:whole-file format/strict review;tokens and objects identical;16 consumer executions.')


if __name__ == '__main__':
    main()
