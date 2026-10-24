"""Verify retained Ground coordinate evidence without extracting the archive."""
from pathlib import Path
import argparse
import hashlib
import io
import json
import re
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
        'source-qualification.json', 'memory/memcheck.log',
        'old-ubsan/qualification.json', 'old-ubsan/metric.log',
        'red-bounds-linux/ubsan.log', 'final-fixture-archive-identity.json',
        'boundary-failure-provenance.json', 'selected-corpus-linux-pre-query.json',
        'selected-benchmarks.json', 'rgn-ground-config-benchmarks-rej1r4kd/regression.json',
    }
    for system in ['windows', 'linux']:
        wanted |= {f'red-{system}/qualification.json', f'coordinates-{system}.json',
                   f'coordinates-{system}.log', f'timer-layout-{system}/qualification.json',
                   f'metric-layout-{system}/qualification.json',
                   f'red-bounds-{system}/qualification.json'}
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
    assert observed == manifest['archive_members']
    assert set(evidence) == wanted
    load = lambda name: json.loads(evidence[name])
    source = load('source-qualification.json')
    assert len(source['source_manifest']) == 8 and len(source['public_headers']) == 194
    assert sum(name.endswith('.h') for name in source['public_headers']) == 193
    assert source['source_manifest'] == qualification['source_manifest']
    for name, digest in source['source_manifest'].items():
        assert observed['after/' + name] == digest
    for system in ['windows', 'linux']:
        for role, count in [('verified', 18), ('ports-qualified', 5)]:
            result = load(selected[role + '-' + system])
            assert result['passed'] and result['tests'] == count
        old = load(f'red-{system}/qualification.json')['negative']
        assert len(old) == 3 and all(item['exit'] == 3 for item in old)
        assert load(f'red-bounds-{system}/qualification.json')['rows'][0]['exit'] == 3
        capture = load(f'coordinates-{system}.json')
        assert capture['exit'] == 0
        for key in ['sparse_admissions', 'boundary_admissions', 'refused_candidates',
                    'outside_projections_refused']:
            assert capture[key] == 12
        assert capture['retained_routes'] == 24
        assert b'12 sparse admissions, 12 boundary admissions, 12 refused wrapped candidates' in evidence[f'coordinates-{system}.log']
        timer = load(f'timer-layout-{system}/qualification.json')
        assert timer['passed'] and timer['rows'][0]['values'] == timer['rows'][1]['values']
        metric = load(f'metric-layout-{system}/qualification.json')
        assert metric['passed'] and metric['private_only']
        assert [row['layout'] for row in metric['rows']] == [['4', '20'], ['8', '24']]
    assert load('old-ubsan/qualification.json')['exit'] != 0
    assert b'runtime error' in evidence['old-ubsan/metric.log']
    assert b'runtime error' in evidence['red-bounds-linux/ubsan.log']
    assert load(selected['memory'])['passed'] and load(selected['memory'])['exit'] == 0
    memory = evidence['memory/memcheck.log']
    counts = re.search(rb'total heap usage: ([\d,]+) allocs, ([\d,]+) frees', memory)
    assert counts and counts[1] == counts[2]
    assert int(counts[1].replace(b',', b'')) == qualification['memcheck_allocations_frees']
    assert b'ERROR SUMMARY: 0 errors' in memory and b'All heap blocks were freed' in memory
    instrumented = load(selected['asan'])
    assert instrumented['passed'] and all(row['exit'] == 0 for row in instrumented['rows'])
    assert instrumented['source_manifest'] == source['source_manifest']
    review = load(selected['review'])
    assert len(review) == 8 and all(row['exit'] == 0 for row in review)
    corpus = load(selected['corpus'])
    assert len(corpus) == 6 and sum(row['pairs'] for row in corpus) == 208
    assert not any(row['collisions'] or row['unreviewed_differences']
                   or not row['stdout_identical'] for row in corpus)
    benchmarks = load(selected['benchmarks'])
    assert benchmarks['passed'] and not benchmarks['failures'] and len(benchmarks['rows']) == 21
    assert sum(row['identical'] for row in benchmarks['rows']) == qualification['identical_benchmark_executables']
    for benchmark in benchmarks['benchmarks'].values():
        assert benchmark['timing']['passed'] and benchmark['timing']['verdict'] == 'passed'
    selection = load('selected-benchmarks.json')
    assert selection['report'] == selected['benchmarks']
    prior = load(selection['prior_refused_report'])
    assert not prior['passed'] and prior['failures']
    assert prior['benchmarks']['ground-navigation']['timing']['verdict'] == 'inconclusive'
    assert prior['native_archives'] == benchmarks['native_archives']
    assert [row['linked'] for row in prior['rows']] == [row['linked'] for row in benchmarks['rows']]
    failed = load('boundary-failure-provenance.json')
    digest = failed['failing_fixture_sha256']
    assert failed['matches_actual_recorded_producer']
    assert observed['fixture-failed-boundary.cpp'] == digest
    assert load(failed['producer'])['producer_manifest']['native/tests/ground_mesh_coordinates_tests.cpp'] == digest
    identity = load('final-fixture-archive-identity.json')
    assert identity['passed'] and identity['before'] == identity['after'] == source['candidate_archives']
    if args.check_source:
        root = folder.parents[3]
        for name, digest in {**source['source_manifest'], **source['public_headers']}.items():
            assert sha((root / name).read_bytes()) == digest, name
    print(f'Verified {len(observed)} files, five coordinate categories, '
          '46 final native/port contracts, 208 pairs and 21 benchmark gates.')


if __name__ == '__main__':
    main()
