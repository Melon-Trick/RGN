"""Verify the retained actuation-owner evidence without rebuilding or scanning the checkout."""
from pathlib import Path
import csv, hashlib, io, json, lzma, re, sys, tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2])
        files = {p.relative_to(owner).as_posix(): p.read_bytes() for p in owner.rglob('*') if p.is_file()}
    else:
        index = json.loads((report/'archive.json').read_text(encoding='utf-8'))
        archive = report/index['archive']
        assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
        files = {}
        with tarfile.open(archive, 'r:xz') as stream:
            for name, entry in index['files'].items():
                value = stream.extractfile(entry['member']).read()
                assert len(value) == entry['bytes'] and sha(value) == entry['sha256'], name
                files[name] = value

    def raw(name):
        return files[name] if name in files else lzma.decompress(files[name+'.xz'])

    def data(name):
        return json.loads(raw(name))

    def outputs(name):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',
                               raw(name).decode().replace('\r\n', '\n'), re.S))

    def functional(value):
        # Historical Lab report contract: only these two root CPU measurements
        # vary; all raw values stay retained and every other field is compared.
        if isinstance(value, dict) and isinstance(value.get('metrics'), dict):
            for key in ('initial_query_milliseconds', 'wall_clock_milliseconds'):
                if key in value['metrics']:
                    value['metrics'][key] = '<measured CPU value>'
        return value

    plan = data('plan.json')
    assert len(plan['paths']) == 4 and plan['wiring'] == ['test/lab/CMakeLists.txt']
    names = set(plan['paths']+plan['wiring'])
    expected = {f'rgn.lab-shared-scene-{i}' for i in range(5)} | {
        'rgn.lab-agent-body', 'rgn.lab-physics-branch', 'rgn.lab-update-observation',
        'rgn.lab-physics-admission', 'rgn.lab-ground-physics'}
    result = {}
    for platform in ('windows', 'linux'):
        before, after = [outputs(f'{phase}-{platform}/native.log') for phase in ('baseline', 'final')]
        assert set(before) == set(after) == expected
        json_lines = 0
        for name in expected:
            old_lines, new_lines = before[name].splitlines(), after[name].splitlines()
            assert len(old_lines) == len(new_lines), name
            for old, new in zip(old_lines, new_lines):
                if old.startswith('{'):
                    assert functional(json.loads(old)) == functional(json.loads(new)), name
                    json_lines += 1
                else:
                    assert old == new, (name, old, new)
        assert json_lines == 19
        for phase in ('baseline', 'final'):
            prefix = f'{phase}-{platform}/'
            assert data(prefix+'command.json')['returncode'] == 0
            assert raw(prefix+'native.log').decode().count('Test Passed.') == 10
            reports = [n for n in files if n.startswith(prefix+'development/') and n.endswith('/regression.json')]
            assert len(reports) == 1
            regression = data(reports[0])
            assert regression['passed'] and len(regression['selected_tests']) == 10
            assert set(regression['scopes']) == {'lab-physics-branch', 'lab-shared-scene', 'lab-agent-body',
                'lab-update-observation', 'lab-physics-admission', 'lab-ground-physics'}
            assert all(s['passed'] for s in regression['stages'])
        inputs = data(f'final-{platform}/inputs.json')
        assert set(inputs) == names
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        baseline = data(f'baseline-{platform}/inputs.json')
        assert len(baseline) == 4
        for name, digest in baseline.items():
            assert sha(raw(f'baseline-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        old_capture = raw(f'baseline-{platform}/source/test/lab/tests/support/shared_scene/capture.h')
        new_capture = raw(f'final-{platform}/source/test/lab/tests/support/shared_scene/capture.h')
        old_capture = old_capture.split(b'struct SceneJourney {', 1)[1].split(b'class CapturedScene', 1)[0]
        new_capture = new_capture.split(b'struct SceneJourney {', 1)[1].split(b'class CapturedScene', 1)[0]
        assert b'JoltPhysicsContextTestAccess::editBackend' in old_capture
        assert b'JoltPhysicsContextTestAccess::editBackend' not in new_capture
        assert b'BodyLockRead' not in new_capture and b'GetMotionProperties' not in new_capture
        assert b'context_.applyStep(commands.primary, commands.extras)' in new_capture
        assert b'after.revision == before.revision + 3' in new_capture
        old_context = raw(f'baseline-{platform}/source/test/lab/src/physics/jolt_context.cpp')
        new_context = raw(f'final-{platform}/source/test/lab/src/physics/jolt_context.cpp')
        assert b'BodyBindings::actuation' in old_context and b'BodyBindings::actuation' not in new_context
        assert data(f'candidate-{platform}/command.json')['returncode'] == 1
        red = raw(f'candidate-{platform}/native.log').decode()
        assert red.count('Test Failed.') == 5 and red.count('Test Passed.') == 5
        assert red.count('same extra/primary invalidations without renewing scene identity') == 5
        candidate = data(f'candidate-{platform}/inputs.json')
        for name in names - {'test/lab/tests/support/shared_scene/capture.h'}:
            assert candidate[name] == inputs[name]
        build_logs = [n.removesuffix('.xz') for n in files if n.startswith(f'candidate-{platform}/development/')
                      and n.removesuffix('.xz').endswith('/build.log')]
        assert len(build_logs) == 1 and 'jolt_scene_step.cpp' in raw(build_logs[0]).decode()
        manifests = [data(f'{phase}-{platform}/component-artifacts.json') for phase in ('baseline', 'final')]
        artifacts = [{row['path']: row for row in manifest} for manifest in manifests]
        assert set(artifacts[0]) == set(artifacts[1]) and len(artifacts[0]) == 161
        counts = {'.csv': 0, '.json': 0, '.ndjson': 0}
        for name in artifacts[0]:
            values=[]
            for phase, rows in zip(('baseline', 'final'), artifacts):
                row=rows[name]; value=raw(f'{phase}-{platform}/'+row['retained'])
                # The manifest's retained path can already include .xz.
                if row['retained'].endswith('.xz'): value=lzma.decompress(value)
                assert len(value) == row['bytes'] and sha(value) == row['sha256']
                values.append(value)
            suffix=Path(name).suffix; counts[suffix]+=1
            if suffix == '.csv': assert values[0] == values[1], name
            elif suffix == '.json': assert functional(json.loads(values[0])) == functional(json.loads(values[1])), name
            else:
                assert [functional(json.loads(line)) for line in values[0].splitlines()] == [functional(json.loads(line)) for line in values[1].splitlines()], name
        assert counts == {'.csv': 12, '.json': 92, '.ndjson': 57}
        journeys=[]
        for value in after.values():
            journeys += [{k: float(v) if k in ('speed','goal_error') else int(v)
                          for k,v in re.findall(r'(\w+)=([^ ]+)', line)}
                         for line in value.splitlines() if line.startswith('service_dynamic_journey ')]
        ground=[r for r in journeys if r['category'] >= 5 and r['finish'] == 0]
        assert len(ground) == 30 and sum(r['members'] for r in ground) == 60
        assert max(r['work'] for r in ground) == 1276 and all(r['speed'] == 0 for r in ground)
        result[platform] = dict(inputs=inputs, stdout_lines=sum(len(v.splitlines()) for v in after.values()),
            stdout={phase:{k:sha(v.encode()) for k,v in values.items()} for phase,values in [('baseline',before),('final',after)]}, stdout_json_lines=json_lines, artifacts=counts,
            ground_arrivals=len(ground), ground_members=sum(r['members'] for r in ground), ground_max_work=max(r['work'] for r in ground))
    assert result['windows']['inputs'] == result['linux']['inputs']
    reviews, formats = data('review-qualified.json'), data('format.json')
    assert len(reviews) == 8 and len(formats) == 4
    assert {(r['source'],r['mode']) for r in reviews} == {(n,m) for n in plan['paths'] for m in ('strict','cognitive')}
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == result['windows']['inputs'][row['source']]
        assert any({**r, 'phase': row['phase']} == row for r in data(row['phase']+'/results.json'))
        assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] and f['passed'] for f in formats)
    configuration=data('configuration.json')
    assert configuration['configure']['returncode'] == 0
    if recording and 'restore' not in configuration:
        print('Functional comparison only; cached output-root restoration pending.')
    else:
        assert configuration['restore']['returncode'] == 0
        assert configuration['restore']['output'] == configuration['original_output']
        for phase in ('configure', 'restore'):
            assert configuration[phase]['command'][0] == configuration['cmake']
            assert '-DCMAKE_MAKE_PROGRAM:FILEPATH='+configuration['ninja'] in configuration[phase]['command']
    cache = data('restored-cache.json')
    if 'restore' in configuration:
        assert cache['RGN_LAB_TEST_OUTPUT_ROOT'] == configuration['original_output']
        assert cache['CMAKE_COMMAND'] == configuration['cmake']
        assert cache['CMAKE_MAKE_PROGRAM'] == configuration['ninja']
    table = list(csv.reader(io.StringIO(raw('metrics.csv').decode())))
    assert table == [['OS','Contrats','Artefacts','Arrivees','Credits max.'],
                     ['Windows','10','161','60','1276'], ['Linux','10','161','60','1276']]
    assert data('render-linux.json')['returncode'] == 0
    if recording:
        (owner/'qualification.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    else:
        assert result == data('qualification.json')
        storage=json.loads((report/'storage.json').read_text(encoding='utf-8'))
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({p:{k:v for k,v in r.items() if k not in ('inputs','stdout')} for p,r in result.items()},indent=2))


if __name__ == '__main__':
    main()
