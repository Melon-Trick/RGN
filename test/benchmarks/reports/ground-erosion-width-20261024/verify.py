"""Verify retained erosion-width evidence without replaying navigation."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import zipfile
import tarfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    data = json.loads((here / 'qualification.json').read_text(encoding='utf-8'))
    assert data['reference_commit'] == '06416cfc'
    with zipfile.ZipFile(here / 'evidence.zip') as archive:
        assert set(archive.namelist()) == set(data['archive_manifest'])
        for name, digest in data['archive_manifest'].items():
            assert hashlib.sha256(archive.read(name)).hexdigest() == digest, name

        corpus = tarfile.open(fileobj=io.BytesIO(archive.read('corpus-evidence.tar.xz')), mode='r:xz')
        assert {member.name for member in corpus.getmembers()} == set(data['corpus_manifest'])
        for name, digest in data['corpus_manifest'].items():
            assert hashlib.sha256(corpus.extractfile(name).read()).hexdigest() == digest, name

        def read(name):
            payload = archive.read(name) if name in data['archive_manifest'] else corpus.extractfile(name).read()
            return json.loads(payload)

        for name in data['development_reports']:
            assert read(name)['passed'], name
        for system in ['windows', 'linux']:
            assert read('before-public-' + system + '/qualification.json')['exit'] == 1
            text = archive.read('before-public-' + system + '/run.log').decode().replace('\r\n', '\n')
            assert 'unsafe_published=3' in text
            assert read('after-contract-' + system + '/qualification.json')['exit'] == 0
        for role, expected in [('before', [285, 0, 357, 285]), ('after', [285, 0, 0, 0])]:
            capture = read('visual/' + role + '.json')
            assert [case['radius'] for case in capture['cases']] == [1, 127, 128, 129]
            assert [sum(case['mask']) for case in capture['cases']] == expected
        memory = read('memory/qualification.json')['rows']
        assert len(memory) == 4
        for row in memory:
            assert row['exit'] == (0 if row['role'] == 'after' else 1)
        assert b'signed integer overflow' in archive.read('memory/before-asan.log')
        for role in ['before', 'after']:
            text = archive.read('memory/' + role + '-memcheck.log')
            assert b'ERROR SUMMARY: 0 errors' in text and b'in use at exit: 0 bytes' in text
        cases = read('corpus-identity-review.json')
        assert len(cases) == 6 and sum(row['pairs'] for row in cases) == 208
        assert all(not row['collisions'] and not row['unreviewed_differences']
                   and row['stdout_identical'] for row in cases)
        gate = read(data['benchmark_report'])
        assert gate['passed'] and len(gate['rows']) == 21 and not gate['failures']
        assert sum(row['identical'] for row in gate['rows']) == 18
        assert set(gate['benchmarks']) == {'ground-navigation', 'ground-streaming', 'ground-scenarios'}
        assert all(row['timing']['passed'] for row in gate['benchmarks'].values())
        assert not read('first-timing-limitation.json')['reuse_performance_verdict']
        assert not read('source-qualification.json')['public_header_delta']
        assert all(read('source-size-' + system + '.json')['exit'] == 0 for system in ['windows', 'linux'])
        assert read('source-qualification.json')['preserved_other_area_functions']
        review = read('final-review/qualification.json')
        assert review[0]['exit'] == 1 and review[1]['exit'] == 0
        errors = re.findall(rb'^.*error:.*$', archive.read('final-review/0.log'), re.MULTILINE)
        assert len(errors) == 12 and all(b'ground_builder_areas.cpp' in row for row in errors)
        profiles = read('profile/sample-review.json')
        assert [row['recorded_samples'] for row in profiles] == [521, 463]
        assert all(row['unknown_weight'] == 0 and row['erosion_stack_weight'] > 0 for row in profiles)
        metrics = read('profile/qualification.json')['rows']
        assert all(row['metrics']['mask_sum'] == 32512500 for row in metrics)
        for role in ['before', 'after']:
            assert b'cpu-clock period' in archive.read('profile/' + role + '.svg')
    if args.check_source:
        root = next(parent for parent in here.parents if (parent / 'native').is_dir())
        for name, expected in data['source_manifest'].items():
            assert hashlib.sha256((root / name).read_bytes()).hexdigest() == expected, name
    print('Erosion evidence verified: red/green, native/FFM, memory, 208 corpus pairs and 21 benchmarks.')


if __name__ == '__main__':
    main()
