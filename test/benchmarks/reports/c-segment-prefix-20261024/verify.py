"""Verify the reuse of the existing short ABI-prefix fixture owner."""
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
        before = z.read('sources/before.c')
        after = z.read('sources/after.c')
        old = b'        RgnTrajectoryConstraint* old = (RgnTrajectoryConstraint*)malloc(prefixes[i]);\n'
        new = (b'        RgnTrajectoryConstraint* old = (RgnTrajectoryConstraint*)rgn_test_copy_prefix(\n'
               b'            &callbacks, sizeof(callbacks), prefixes[i]);\n')
        expected = before.replace(b'#include <string.h>\n', b'#include <string.h>\n\n#include "c_api_test_buffer.h"\n')
        expected = expected.replace(old, new).replace(b'        memcpy(old, &callbacks, prefixes[i]);\n', b'')
        assert expected == after and b'NOLINT' not in after
        assert json.loads(z.read('runs/before-review.json'))['exit'] == 1
        assert json.loads(z.read('runs/after-review.json'))['exit'] == 0
        assert len(re.findall(rb'^.+?:\d+:\d+: error:', z.read('runs/before-review.log'), re.MULTILINE)) == 1
        assert not re.search(rb'\b(?:warning|error):', z.read('runs/after-review.log'))
        assert len(q['feedback']) == 4
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count == 4
        for system in ['windows', 'linux']:
            a = json.loads(z.read('runs/before-artifacts-' + system + '/identity.json'))
            b = json.loads(z.read('runs/after-artifacts-' + system + '/identity.json'))
            assert a[2:] == b[2:] and a[2]['name'] == 'native.a'
            for role, identities in [('before', a), ('after', b)]:
                assert digest(z.read('runs/' + role + '-artifacts-' + system + '/fixture.o')) == identities[0]['sha256']
        memory = json.loads(z.read('runs/memory/qualification.json'))
        assert memory['passed'] and len(memory['rows']) == 4
        for row in memory['rows']:
            assert row['exit'] == 0
            if row['mode'] == 'memcheck':
                log = z.read('runs/memory/' + row['role'] + '-memcheck.log')
                assert b'0 errors from 0 contexts' in log and b'in use at exit: 0 bytes in 0 blocks' in log
                assert b'22 allocs, 22 frees, 75,074 bytes allocated' in log
            else:
                assert not z.read('runs/memory/' + row['role'] + '-asan.log')
        if args.check_source:
            root = folder.parents[3]
            assert (root / q['source']).read_bytes().replace(b'\r\n', b'\n') == after
            assert (root / 'native/tests/c_api_test_buffer.h').read_bytes().replace(b'\r\n', b'\n') == z.read('sources/c_api_test_buffer.h')
    print('Verified four categories: shared short-prefix owner; strict C consumer;16 historical contracts; memory/production identities.')


if __name__ == '__main__':
    main()
