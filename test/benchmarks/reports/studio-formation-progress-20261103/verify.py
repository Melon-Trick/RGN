"""Check the retained Studio journeys and historical artifact comparisons."""
from pathlib import Path
import hashlib
import io
import json
import re
import sys
import tarfile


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

    def artifacts(phase, platform):
        prefix = f'{phase}-{platform}/'
        result = {}
        with tarfile.open(fileobj=io.BytesIO(files[prefix + 'artifacts.tar.xz']), mode='r:xz') as stream:
            for name, entry in data(prefix + 'artifacts.json').items():
                raw = stream.extractfile(name).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
                result[name] = raw
        return result

    # Explicit report timing fields. Every other field, including routes,
    # constraints, native work, poses and refusals, must remain exactly equal.
    timings = {'/agents/*/query_ms', '/build_ms', '/build_phases_ms/agent_worlds',
               '/build_phases_ms/collision', '/build_phases_ms/debug', '/build_phases_ms/ground',
               '/build_phases_ms/planning', '/build_phases_ms/volume', '/build_phases_ms/world',
               '/formation/calculation_ms', '/ground_stages_ns/detail', '/ground_stages_ns/links',
               '/ground_stages_ns/raster', '/ground_stages_ns/regions', '/last_audit_ms', '/last_step_ms'}

    def normalize(value, path=''):
        if isinstance(value, dict):
            return {k: normalize(v, path + '/' + k) for k, v in value.items()
                    if path + '/' + k not in timings}
        if isinstance(value, list):
            return [normalize(v, path + '/*') for v in value]
        return value

    plan = data('plan.json')
    backend = data('backend-paired.json')
    previous = report.parent / 'formation-progress-contract-20261103'
    previous_index = json.loads((previous / 'archive.json').read_bytes())
    previous_archive = previous / previous_index['archive']
    assert sha(previous_archive.read_bytes()) == backend['archive_sha256']
    with tarfile.open(previous_archive, 'r:xz') as stream:
        for name, key in [('backend-legacy.cpp', 'archive_entry'),
                          ('consumer-legacy.h', 'consumer_archive_entry')]:
            entry = previous_index['files'][backend[key]]
            original = stream.extractfile(entry['member']).read()
            assert sha(original) == entry['sha256']
            assert original.replace(b'\r\n', b'\n') == files[name].replace(b'\r\n', b'\n')
    assert data('restoration-paired.json')['exact_bytes_restored']
    for name, digest in [('backend-current.cpp', 'current'), ('backend-legacy.cpp', 'legacy'),
                         ('consumer-current.h', 'consumer_current'), ('consumer-legacy.h', 'consumer_legacy')]:
        assert sha(files[name].replace(b'\r\n', b'\n')) == backend[digest]
    result = {}
    for platform in ('windows', 'linux'):
        prefix = f'final-{platform}/'
        reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['passed'] and regression['scopes'] == ['studio-formation-progress']
        assert regression['selected_tests'] == ['rgn.editor-moving-formations']
        assert all(s['passed'] for s in regression['stages'])
        assert data(prefix + 'command.json')['returncode'] == 0
        inputs = data(prefix + 'inputs.json')
        for name, digest in inputs.items():
            assert sha(files[prefix + 'source/' + name].replace(b'\r\n', b'\n')) == digest
        assert inputs[backend['source']] == backend['current']
        assert inputs[backend['consumer']] == backend['consumer_current']
        log = files[prefix + 'native.log'].decode().replace('\r\n', '\n')
        assert log.count('Test Passed.') == 1
        rows = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                for line in log.splitlines() if line.startswith('studio_formation_progress ')]
        assert len(rows) == 15
        assert {(r['category'], r['variant']) for r in rows} == {(c, v) for c in range(5) for v in range(3)}
        for row in rows:
            assert row['volume'] == int(row['variant'] != 2)
            if row['category'] < 2:
                assert row['status'] == row['failure'] == 0 and row['tracks'] == 2
                assert row['actor_frames'] > 0 and row['native_steps'] > 0
            elif row['category'] == 2:
                assert row['decoder_refused'] == 1 and row['actor_frames'] == row['tracks'] == 0
            else:
                assert row['status'] == 3 and row['failure'] == 1
                assert row['native_steps'] == row['actor_frames'] == row['tracks'] == 0
                assert row['built'] == int(row['category'] == 3)
        red = files[f'red-{platform}/native.log'].decode().replace('\r\n', '\n')
        assert data(f'red-{platform}/command.json')['returncode'] != 0
        failures = [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                    for line in red.splitlines() if line.startswith('studio_formation_progress ')
                    and 'admission_refused=1' in line]
        assert len(failures) == 3 and {r['variant'] for r in failures} == {0, 1, 2}
        for row in failures:
            assert row['category'] == 0 and row['status'] == 2 and row['failure'] == 5
            assert row['native_steps'] == 1 and row['actor_frames'] == row['tracks'] == 0
        assert data(f'red-{platform}/inputs.json')[backend['source']] == backend['legacy']
        assert data(f'red-{platform}/inputs.json')[backend['consumer']] == backend['consumer_legacy']
        build_logs = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/build.log')]
        assert len(build_logs) == 1 and b'navigation_moving_formation.cpp' in files[build_logs[0]]
        before, after = [artifacts(phase, platform) for phase in ('reference', 'final')]
        assert len(before) == 16 and set(before) <= set(after)
        for name in before:
            if name.endswith('.csv'):
                assert before[name] == after[name], name
            else:
                assert normalize(json.loads(before[name])) == normalize(json.loads(after[name])), name
        result[platform] = dict(inputs=inputs, rows=rows, historical_files=16, exact_csv=4,
                                compared_json=12, native_tests=1)
    assert result['windows']['rows'] == result['linux']['rows']
    assert result['windows']['inputs'] == result['linux']['inputs']
    formats = data('format.json')
    reviews = data('review-final-checked/results.json')
    assert len(formats) == 1 and len(reviews) == 2
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == result['windows']['inputs'][row['source']]
    assert formats[0]['lf_sha256'] == result['windows']['inputs'][formats[0]['source']]
    for platform in ('windows', 'linux'):
        retired = data('component-retirement-' + platform + '.json')['rows']
        assert sum(row.get('retired', False) for row in retired) == 46
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print('Studio: 15 cases, one CTest per OS; 4 historical CSV exact and 12 JSON unchanged outside explicit timing fields.')


if __name__ == '__main__':
    main()
