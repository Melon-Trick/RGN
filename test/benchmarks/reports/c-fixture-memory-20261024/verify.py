"""Verify the C fixture memory contracts and the bounded configured-C review."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def errors(data):
    return re.findall(rb'^.+?:\d+:\d+: error:.*$', data, re.MULTILINE)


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
        old = json.loads(z.read('runs/before-review/receipt.json'))
        new = json.loads(z.read('runs/after-review/receipt.json'))
        assert len(old) == len(new) == 6 and sum(row['exit'] != 0 for row in old) == 5
        assert all(row['exit'] == 0 for row in new)
        assert sum(len(errors(z.read('runs/before-review/' + str(i) + '.log'))) for i in range(6)) == 49
        assert not any(errors(z.read('runs/after-review/' + str(i) + '.log')) for i in range(6))
        annotations = sum(z.read('sources/after/' + s).count(b'NOLINTNEXTLINE(') -
                          z.read('sources/before/' + s).count(b'NOLINTNEXTLINE(') for s in q['sources'])
        assert annotations == 10
        deferred = 'native/tests/c_api_deferred_visibility_tests.c'
        before = z.read('sources/before/' + deferred)
        after = z.read('sources/after/' + deferred)
        assert before.count(b'memcpy(') == 3 and before.count(b'memset(') == 1
        assert b'memcpy(' not in after and b'memset(' not in after
        assert after.count(b'rgn_test_copy_prefix(') == 1
        assert b'legacy_query.struct_size = (uint32_t)(prefix + tail);' in after
        assert b'legacy_query.visibility_policy = UINT32_MAX;' in after
        assert b'prefix + tail);' in after
        for stem in ['c_api_arrival_layout_tests.c', 'c_api_rested_arrivals_tests.c', 'c_api_stationary_ground_tests.c']:
            path = 'native/tests/' + stem
            a = z.read('sources/before/' + path)
            b = z.read('sources/after/' + path)
            assert a.count(b'memcmp(') == b.count(b'memcmp(')
            assert b'(const unsigned char*)' in b
        header = z.read('sources/after/native/tests/include/arrival_layout_cases.h')
        assert b'static_assert(sizeof(value) == sizeof(word)' in header
        assert b'_Static_assert(sizeof(value) == sizeof(word)' in header
        identity_source = 'native/tests/c_api_tests.c'
        a = z.read('sources/before/' + identity_source)
        b = z.read('sources/after/' + identity_source)
        assert b.replace(b'#include <rgn/navigation/foundation/navigation_identity_values.h>\n', b'') == a
        initial = json.loads(z.read('runs/configured-c-review/qualification.json'))
        final = json.loads(z.read('runs/configured-c-review/final-qualification.json'))
        assert not initial['passed'] and final['passed']
        assert final['files'] == 23 and final['recipes'] == 27
        assert [row['recipe'] for row in initial['rows'] if row['exit'] != 0] == [6]
        assert initial['rows'][:6] == final['rows'][:6] and initial['rows'][7:] == final['rows'][7:]
        assert len(errors(z.read('runs/configured-c-review/6/analysis.log'))) == 1
        assert not errors(z.read('runs/configured-c-review/identity-final.log'))
        a = json.loads(z.read('runs/configured-c-review/source-manifest.json'))
        b = json.loads(z.read('runs/configured-c-review/final-source-manifest.json'))
        assert [s for s in a if a[s] != b[s]] == [identity_source]
        reference = json.loads(z.read('reference-api-advisories.json'))
        assert len(reference) == 94
        covered = {row['source'] for row in final['rows']} | {'native/include/rgn/native_api.h', 'native/tests/include/arrival_layout_cases.h'}
        assert {row['file'] for row in reference} <= covered
        assert len(q['feedback']) == 8
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count
        assert sum(q['feedback'].values()) == 28
        for system in ['windows', 'linux']:
            assert z.read('runs/before-' + system + '-identity.json') == z.read('runs/after-' + system + '-identity.json')
            replay = json.loads(z.read('runs/after-replay-' + system + '/qualification.json'))
            assert replay['passed'] and len(replay['rows']) == 6
            for row in replay['rows']:
                stem = row['name'].removeprefix('rgn.')
                for suffix in ['stdout', 'stderr']:
                    assert z.read('runs/before-replay-' + system + '/' + stem + '.' + suffix) == z.read('runs/after-replay-' + system + '/' + stem + '.' + suffix)
            faults = json.loads(z.read('runs/faults-' + system + '/qualification.json'))
            assert faults['passed'] and len(faults['rows']) == 4
            for row in faults['rows']:
                assert row['exit'] == row['expected_exit'] != 0
        memory = json.loads(z.read('runs/memory/qualification.json'))
        assert memory['passed'] and len(memory['rows']) == 22
        assert sum(row['mode'] == 'memcheck' for row in memory['rows']) == 12
        for row in memory['rows']:
            assert row['exit'] == 0
            ending = 'memcheck' if row['mode'] == 'memcheck' else 'asan'
            log = z.read('runs/memory/' + row['role'] + '-' + row['name'] + '-' + ending + '.log')
            if ending == 'memcheck':
                assert b'0 errors from 0 contexts' in log and b'in use at exit: 0 bytes in 0 blocks' in log
            else:
                assert b'ERROR: AddressSanitizer' not in log and b'runtime error:' not in log
        if args.check_source:
            root = folder.parents[3]
            for source in q['sources']:
                assert (root / source).read_bytes().replace(b'\r\n', b'\n') == z.read('sources/after/' + source)
    print('Verified five categories: bounded fixture owners;50 local diagnostics resolved;27 configured C recipes;52 historical executions;8 negative probes;22 memory runs.')


if __name__ == '__main__':
    main()
