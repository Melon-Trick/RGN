"""Verify the bounded C ABI initializer audit and retained non-regression evidence."""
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
    assert q['passed'] and len(q['categories']) == 5
    archive = folder / 'evidence.zip'
    assert digest(archive.read_bytes()) == q['evidence_sha256']
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read('manifest.json'))
        assert set(z.namelist()) == set(manifest) | {'manifest.json'}
        for name, row in manifest.items():
            data = z.read(name)
            assert digest(data) == row['sha256'] and len(data) == row['bytes'], name
        source = q['source']
        before = z.read('sources/before/' + source)
        after = z.read('sources/after/' + source)
        note = (b'    // Exactly one live local ABI object; the extent is sizeof that same object.\n'
                b'    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)\n')
        assert after.count(note) == 4 and after.replace(note, b'') == before
        old_errors = []
        for role in ['before', 'after']:
            receipts = json.loads(z.read('runs/' + role + '-review/receipt.json'))
            assert len(receipts) == 3
            for i, row in enumerate(receipts):
                log = z.read('runs/' + role + '-review/' + str(i) + '.log').decode()
                errors = re.findall(r'^(.+?):(\d+):(\d+): error: (.*)$', log, re.MULTILINE)
                if role == 'before':
                    assert row['exit'] != 0 and len(errors) == 4
                    old_errors.extend(errors)
                else:
                    assert row['exit'] == 0 and not errors
        assert len(set(old_errors)) == 4
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count == 8
        assert len(q['feedback']) == 4
        for system in ['windows', 'linux']:
            for i in range(4):
                suffix = '-preprocess-' + system + '/' + str(i) + '.i'
                assert z.read('runs/before' + suffix) == z.read('runs/after' + suffix)
            for language in ['c', 'cxx']:
                suffix = '-probe-' + system + '/' + language + '/init_probe.o'
                assert z.read('runs/before' + suffix) == z.read('runs/after' + suffix)
            for role in ['before', 'after']:
                data = json.loads(z.read('runs/' + role + '-probe-' + system + '/qualification.json'))
                assert data['passed'] and len(data['rows']) == 2
                assert all(row['passed'] and row['cases'] == 12 and row['exit'] == 0 for row in data['rows'])
            a = json.loads(z.read('runs/before-' + system + '-objects.json'))
            b = json.loads(z.read('runs/after-' + system + '-objects.json'))
            assert a == b and len(a) == 82
            a = json.loads(z.read('runs/before-' + system + '-identity.json'))
            b = json.loads(z.read('runs/after-' + system + '-identity.json'))
            assert a[0] == b[0], system + ' native archive changed'
            if system == 'linux':
                assert a == b
        memory = json.loads(z.read('runs/memory/qualification.json'))
        assert memory['passed'] and len(memory['rows']) == 4
        for row in memory['rows']:
            assert row['exit'] == 0 and row['cases'] == 12
            log = z.read('runs/memory/' + row['language'] + '-' + row['mode'] + '.log').decode()
            assert 'cohort initializer guards passed:12' in log
            if row['mode'] == 'memcheck':
                assert '0 errors from 0 contexts' in log and 'in use at exit: 0 bytes in 0 blocks' in log
        if args.check_source:
            assert (folder.parents[3] / source).read_bytes().replace(b'\r\n', b'\n') == after
    print('Verified: four bounded API annotations; three strict C consumers; unchanged preprocessing/objects;32 ABI test executions;96 guarded cases plus48 instrumented cases.')


if __name__ == '__main__':
    main()
