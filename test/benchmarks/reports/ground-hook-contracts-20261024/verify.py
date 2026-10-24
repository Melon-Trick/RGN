"""Verify Ground hook compatibility, exact code/data equivalence and retained refusals."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def normalized(data):
    text = data.decode()
    text = re.sub(r'^\s*namespace\s*\{\s*$', '', text, flags=re.MULTILINE)
    text = re.sub(r'^\s*}\s*// namespace\s*$', '', text, flags=re.MULTILINE)
    text = re.sub(r'^#include[^\n]*\n', '', text, flags=re.MULTILINE)
    text = re.sub(r'\bstatic\s+', '', text)
    for name in ['size_t', 'malloc', 'free']:
        text = text.replace('std::' + name, name)
    text = re.sub(r'\bNULL\b', 'nullptr', text)
    text = re.sub(r'(\bs\w+\s*=\s*)0(?=\s*;)', r'\1nullptr', text)
    pieces = re.findall(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/|\S', text, re.DOTALL)
    return [p for p in pieces if not p.startswith('//') and not p.startswith('/*')]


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
        annotations = 0
        for source in q['sources']:
            before = z.read('sources/before/' + source)
            after = z.read('sources/after/' + source)
            assert before.split(b'#include')[0] == after.split(b'#include')[0]
            assert normalized(before) == normalized(after), source
            annotations += after.count(b'NOLINTNEXTLINE(cppcoreguidelines-no-malloc)')
        assert annotations == 4
        before = json.loads(z.read('runs/before-review/receipt.json'))
        after = json.loads(z.read('runs/after-review/receipt.json'))
        assert [row['exit'] for row in before] == [1, 1, 1, 1]
        assert [row['exit'] for row in after] == [0, 0, 0, 0]
        count = sum(len(re.findall(rb'^.+?:\d+:\d+: error:', z.read('runs/before-review/' + str(i) + '.log'), re.MULTILINE)) for i in range(4))
        assert count == 21
        for system in ['windows', 'linux']:
            a = json.loads(z.read('runs/before-objects-' + system + '/qualification.json'))['rows']
            b = json.loads(z.read('runs/after-objects-' + system + '/qualification.json'))['rows']
            assert len(a) == len(b) == 4 and sum(len(row['public_symbols']) for row in a) == 10
            for i, (old, new) in enumerate(zip(a, b)):
                assert old['source'] == new['source'] and old['sections'] == new['sections']
                assert old['public_symbols'] == new['public_symbols']
                for suffix in ['code.txt', 'relocations.txt']:
                    assert z.read('runs/before-objects-' + system + '/' + str(i) + '-' + suffix) == z.read('runs/after-objects-' + system + '/' + str(i) + '-' + suffix)
                for role, row in [('before', old), ('after', new)]:
                    assert digest(z.read('runs/' + role + '-objects-' + system + '/' + str(i) + '.o')) == row['object_sha256']
            for role in ['before', 'after']:
                probe = json.loads(z.read('runs/' + role + '-probe-' + system + '/qualification.json'))
                assert probe['passed'] and len(probe['rows']) == 4
                for row in probe['rows']:
                    assert row['exit'] == 0
                    expected = 40 if row['mode'].startswith('disabled') else 47
                    log = z.read('runs/' + role + '-probe-' + system + '/' + row['mode'] + '.log')
                    assert ('hooks checks=' + str(expected)).encode() in log and b'passed=1' in log
            for mode in ['debug', 'release', 'disabled', 'disabled-release']:
                assert z.read('runs/before-probe-' + system + '/' + mode + '.log') == z.read('runs/after-probe-' + system + '/' + mode + '.log')
        assert len(q['feedback']) == 4
        for path, count in q['feedback'].items():
            result = json.loads(z.read(path))
            assert result['passed'] and result['tests'] == count == 5
        memory = json.loads(z.read('runs/memory/qualification.json'))
        assert memory['passed'] and len(memory['rows']) == 16
        assert sum(row['tool'] == 'memcheck' for row in memory['rows']) == 8
        for row in memory['rows']:
            assert row['exit'] == 0
            ending = 'memcheck' if row['tool'] == 'memcheck' else 'asan'
            log = z.read('runs/memory/' + row['role'] + '-' + row['mode'] + '-' + ending + '.log')
            if ending == 'memcheck':
                assert b'0 errors from 0 contexts' in log and b'in use at exit: 0 bytes in 0 blocks' in log
                assert b'15 allocs, 15 frees' in log
            else:
                assert b'ERROR: AddressSanitizer' not in log and b'runtime error:' not in log
        if args.check_source:
            root = folder.parents[3]
            for source in q['sources']:
                assert (root / source).read_bytes().replace(b'\r\n', b'\n') == z.read('sources/after/' + source)
            for header in q['headers']:
                assert (root / header).read_bytes().replace(b'\r\n', b'\n') == z.read('headers/' + header)
    print('Verified five categories:typed hooks;21 diagnostics;8 objects/code/data/relocations;696 checks+20 consumers;16 memory runs.')


if __name__ == '__main__':
    main()
