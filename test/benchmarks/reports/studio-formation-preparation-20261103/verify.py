"""Authenticate phase extraction, unchanged native work and bounded retained evidence."""
from pathlib import Path
import hashlib
import json
import re
import sys
import tarfile
import xml.etree.ElementTree as ET


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2])
        files = {p.relative_to(owner).as_posix(): p.read_bytes()
                 for p in owner.rglob('*') if p.is_file()}
    else:
        index = json.loads((report / 'archive.json').read_bytes())
        archive = report / index['archive']
        assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
        files = {}
        with tarfile.open(archive, 'r:xz') as stream:
            for name, entry in index['files'].items():
                raw = stream.extractfile(entry['member']).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
                files[name] = raw

    def data(name):
        return json.loads(files[name])

    producer = 'modules/rgn-studio/src/runner_moving_formation.cpp'
    expected_tests = {'rgn.editor-moving-formations', 'rgn.editor-moving-formation-corpus'}
    result = {}
    for platform in ('windows', 'linux'):
        phases = {}
        for phase in ('reference', 'final'):
            prefix = f'{phase}-{platform}/'
            assert data(prefix + 'command.json')['returncode'] == 0
            reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert regression['passed'] and regression['scopes'] == ['studio-formation-preparation']
            assert set(regression['selected_tests']) == expected_tests
            assert all(stage['passed'] for stage in regression['stages'])
            junit = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/tests.xml')]
            assert len(junit) == 1
            cases = ET.fromstring(files[junit[0]]).findall('.//testcase')
            assert {c.attrib['name'] for c in cases} == expected_tests
            assert all(c.find('failure') is None and c.find('skipped') is None for c in cases)
            inputs = data(prefix + 'inputs.json')
            for name, digest in inputs.items():
                if name.endswith('.obj'):
                    current = report.parents[3] / name
                    assert sha(current.read_bytes().replace(b'\r\n', b'\n')) == digest
                else:
                    assert sha(files[prefix + 'source/' + name].replace(b'\r\n', b'\n')) == digest
            manifest = data(prefix + 'artifacts.json')
            assert len(manifest['rows']) == 79
            assert manifest['overrun'] == (phase == 'reference')
            if phase == 'reference':
                assert not data(prefix + 'protocol-failure.json')['native_tests_retried']
                assert manifest['budget_bytes'] == 128 * 1024 * 1024
            else:
                assert manifest['budget_bytes'] == 256 * 1024 * 1024
            log = files[prefix + 'native.log'].decode().replace('\r\n', '\n')
            assert 'fixed external formation executions=12' in log
            allocations = [line for line in log.splitlines() if line.startswith('studio_formation_allocation ')]
            assert len(allocations) == 15 and all('partial=0 ' in line for line in allocations)
            corpus = [line for line in log.splitlines() if re.match(r'^(ground|volume)-.* arrival=', line)]
            assert len(corpus) == 12
            phases[phase] = dict(inputs=inputs, rows=manifest['rows'], corpus=corpus,
                                 allocations=allocations, output_bytes=manifest['bytes'])
        before, after = phases['reference'], phases['final']
        assert before['inputs'][producer] == data('baseline-review.json')['lf_sha256']
        assert before['inputs'][producer] != after['inputs'][producer]
        assert {k: v for k, v in before['inputs'].items() if k != producer} == {
            k: v for k, v in after['inputs'].items() if k != producer}
        assert before['corpus'] == after['corpus']
        assert before['allocations'] == after['allocations']
        assert set(before['rows']) == set(after['rows'])
        for name, old in before['rows'].items():
            new = after['rows'][name]
            assert old.get('canonical_sha256', old['sha256']) == new.get('canonical_sha256', new['sha256']), name
            if 'moving_formation' in old:
                assert old['moving_formation'] == new['moving_formation'], name
        assert data(f'reference-{platform}/libraries.json') == data(f'final-{platform}/libraries.json')
        build_logs = [n for n in files if n.startswith(f'final-{platform}/development/') and n.endswith('/build.log')]
        assert len(build_logs) == 1 and b'runner_moving_formation.cpp' in files[build_logs[0]]
        result[platform] = dict(inputs=after['inputs'], native_tests=2, corpus=after['corpus'],
                                allocations=after['allocations'], compared_files=79,
                                exact_csv=16, compared_json=63, output_bytes=after['output_bytes'])
    assert result['windows']['inputs'] == result['linux']['inputs']
    reference = files['reference-windows/source/' + producer].decode().replace('\r\n', '\n')
    final = files['final-windows/source/' + producer].decode().replace('\r\n', '\n')
    stamp = data('preservation.json')
    marker = 'bool Runner::stepMovingFormation('
    assert reference[reference.index(marker):] == final[final.index(marker):]
    assert sha(final[final.index(marker):].encode()) == stamp['step_exact_lf_sha256']
    start = final.index('    const auto admit =')
    lease = final[start:final.index('    if (!admit(actors_.size()', start)]
    assert sha(lease.encode()) == stamp['lease_exact_lf_sha256']
    assert "function 'prepareMovingFormation' has cognitive complexity of 35" in files['baseline-cognitive.log'].decode()
    reviews, formats = data('review-final/results.json'), data('format.json')
    assert len(reviews) == 2 and len(formats) == 1
    for row in reviews + formats:
        assert row['lf_sha256'] == result['windows']['inputs'][producer] and row.get('returncode', 0) == 0
    for platform in ('windows', 'linux'):
        retired = data('component-retirement-' + platform + '.json')['rows']
        assert len(retired) == 79 and all(row.get('retired') for row in retired)
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print('Preparation: two direct CTests per OS; 16 CSV exact, 63 JSON canonical hashes and native work/memory unchanged.')


if __name__ == '__main__':
    main()
