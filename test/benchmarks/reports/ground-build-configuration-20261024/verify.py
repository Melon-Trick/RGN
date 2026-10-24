"""Verify the retained Ground configuration and frozen-intent qualification."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    data = json.loads((here / 'qualification.json').read_text(encoding='utf-8'))
    assert data['reference_commit'] == 'bd81b9f5'
    with zipfile.ZipFile(here / 'evidence.zip') as archive:
        assert set(archive.namelist()) == set(data['archive_manifest'])
        for name, digest in data['archive_manifest'].items():
            assert hashlib.sha256(archive.read(name)).hexdigest() == digest, name
        corpus = tarfile.open(fileobj=io.BytesIO(archive.read('corpus-evidence.tar.xz')), mode='r:xz')
        assert {member.name for member in corpus.getmembers()} == set(data['corpus_manifest'])
        for name, digest in data['corpus_manifest'].items():
            assert hashlib.sha256(corpus.extractfile(name).read()).hexdigest() == digest, name

        def read(name):
            return json.loads(archive.read(name) if name in data['archive_manifest'] else corpus.extractfile(name).read())

        for name in data['development_reports']:
            assert read(name)['passed'], name
        for system in ['windows', 'linux']:
            assert read('before-public-contract-' + system + '/qualification.json')['exit'] == 1
            assert read('after-public-contract-' + system + '/qualification.json')['exit'] == 0
            assert read('before-snapshot-' + system + '/qualification.json')['exit'] == 1
            assert read('after-snapshot-' + system + '/qualification.json')['exit'] == 0
            assert all(row['exit'] == 0 for row in read('after-public-' + system + '/qualification.json')['rows'])
        red = read('before-frozen-sanitized/qualification.json')['rows']
        casts = [x for x in red if 'outside the range of representable' in x['diagnostic']]
        squares = [x for x in red if 'signed integer overflow' in x['diagnostic']]
        assert len(casts) == 5 and len(squares) == 2
        memory = read('memory/qualification.json')
        assert memory['passed'] and all(row['exit'] == 0 for row in memory['rows'])
        assert len([row for row in memory['rows'] if row['phase'] == 'compile']) == 5
        log = archive.read('memory/memcheck.log')
        assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes' in log
        reviewed = read('final-review/qualification.json')
        assert len(reviewed) == 10 and all(row['exit'] == 0 for row in reviewed)
        source = read('source-qualification.json')
        assert source['scalar_predicate_preserved'] and source['builder_body_after_context_preserved']
        assert not source['public_header_or_schema_delta']
        assert len(source['wide_area_body_reviews']) == 7
        for row in source['wide_area_body_reviews']:
            name = row['source']
            before = archive.read('original-files/' + name).decode().replace('\r\n', '\n')
            after = archive.read('final-sources/' + name).decode().replace('\r\n', '\n')
            assert 'std::int64_t' not in before
            normalized = after.replace('std::int64_t', 'int')
            if '#include <cstdint>' not in before:
                normalized = normalized.replace('#include <cstdint>\n', '', 1)
            assert before == normalized, name
        paired = read('corpus-identity-review.json')
        assert len(paired) == 6 and sum(row['pairs'] for row in paired) == 208
        assert all(row['stdout_identical'] and not row['collisions'] and not row['unreviewed_differences'] for row in paired)
        gate = read(data['benchmark_report'])
        assert gate['passed'] and len(gate['rows']) == 21 and not gate['failures']
        assert sum(row['identical'] for row in gate['rows']) == 18
        assert len(gate['benchmarks']) == 3 and all(row['timing']['passed'] for row in gate['benchmarks'].values())
        for _, path in read('visual-captures.json').items():
            capture = read(path)
            assert all(value > 0 for value in capture['timings_ms'].values())
        assert data['private_abi_reference_policy'] == 'reference comparisons use unchanged public types only'
    if args.check_source:
        root = next(parent for parent in here.parents if (parent / 'native').is_dir())
        for name, digest in data['source_manifest'].items():
            assert hashlib.sha256((root / name).read_bytes()).hexdigest() == digest, name
    print('Ground configuration verified: full region domain, frozen intent, seven original UB cases, memory, 208 pairs and21 benchmarks.')


if __name__ == '__main__':
    main()
