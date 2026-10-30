"""Verify retained actuation configuration evidence without building or simulating."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import subprocess
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def manifest(archive):
    for name, expected in json.load(archive.extractfile('MANIFEST.json')).items():
        raw = archive.extractfile(name).read()
        assert len(raw) == expected['bytes'] and sha(raw) == expected['sha256'], name


def nested(archive, name):
    child = tarfile.open(fileobj=io.BytesIO(archive.extractfile(name).read()))
    manifest(child)
    return child


def one(archive, prefix, suffix):
    names = [n for n in archive.getnames() if n.startswith(prefix) and n.endswith(suffix)]
    assert len(names) == 1, names
    return archive.extractfile(names[0]).read()


def receipt(archive, prefix, tests, passed=True, python_count=None):
    result = json.loads(one(archive, prefix, '/regression.json'))
    assert result['passed'] is passed and set(result['selection']['tests']) == tests
    xml = ET.fromstring(one(archive, prefix, '/tests.xml'))
    cases = xml.findall('.//testcase')
    assert {c.attrib['name'] for c in cases} == {'rgn.' + name for name in tests}
    assert all(c.find('skipped') is None for c in cases)
    assert all(c.find('failure') is None for c in cases) is passed
    if python_count:
        output = one(archive, prefix, '/python-test_configuration_catalog.log')
        assert ('Ran ' + str(python_count) + ' tests').encode() in output and b'OK' in output
    output = one(archive, prefix, '/tests.xml')
    # CTest truncates passing JUnit stdout at 1024 bytes. The full native log is
    # a separate retained input, not reconstructed from the truncated display.
    for name in [prefix + 'LastTest.log', 'LastTest.log']:
        if name in archive.getnames():
            output += archive.extractfile(name).read()
    return output


def body_metrics(output, final=True, scalars=False):
    expected = b'actuation_settings_defaults=3 selected_worlds=18 free_steps=72 refusals=15 '
    expected += b'response_refusals=5 ' if final else b''
    assert expected + b'owned_inputs=15 mismatches=0' in output
    if scalars:
        assert b'nonfinite_other_cases=57 unexpected_admissions=0' in output


def decode_metrics(output, composed=False):
    assert b'scenario_actuation_omitted=1 selected=18 refused=17' in output
    if composed:
        assert b'configured_composed_success=2 zero_clamp_incomplete=1 response_refused_before_backend=1' in output
        assert b'composed_failure_cases=14 finite_mismatches=0 clock_mismatches=0 frame_mismatches=0 event_mismatches=0' in output


def compare(before, after, name):
    if name.endswith('/summary.json'):
        a, b = json.loads(before), json.loads(after)
        for field in ['initial_query_milliseconds', 'wall_clock_milliseconds']:
            del a['metrics'][field]
            del b['metrics'][field]
        assert a == b, name
    else:
        assert before == after, name


def configured(read, prefix, original):
    results = {}
    for name in ['selected-0', 'selected-1', 'zero-clamp', 'response-refused']:
        source = json.loads(read(prefix + name + '/input.json'))
        expected = json.loads(json.dumps(original))
        expected['telemetry_stride'] = 1  # Full terminal-frame observation, no changed motion limit.
        if name.startswith('selected-'):
            assert original['agent']['gravity_factor'] == 0
            expected['gravity'] = [1, -2, -3]
            expected['agent']['linear_damping'] = 0 if name == 'selected-0' else .75
            expected['agent']['maximum_linear_velocity'] = 8
        elif name == 'zero-clamp':
            expected['agent']['maximum_linear_velocity'] = 0
        else:
            expected['gravity'] = [struct.unpack('f', b'\xff\xff\x7f\x7f')[0], 0, 0]
            expected['agent']['gravity_factor'] = 4
            expected['agent']['linear_damping'] = 0
        assert source == expected, name
        root = prefix + name + '/run/'
        summary = json.loads(read(root + 'summary.json'))
        frames = [json.loads(line) for line in read(root + 'frames.ndjson').splitlines()]
        events = [json.loads(line) for line in read(root + 'events.ndjson').splitlines()]
        metrics = summary['metrics']
        assert frames[-1]['simulation_time'] == events[-1]['simulation_time'] == metrics['simulation_seconds']
        assert all(isinstance(frames[-1][key][axis], (int, float)) for key in ['position', 'velocity'] for axis in ['x', 'y', 'z'])
        if name.startswith('selected-'):
            assert summary['passed'] and all(summary['checks'].values())
            assert 0 < metrics['steps'] <= original['maximum_steps']
        elif name == 'zero-clamp':
            assert not summary['passed'] and not summary['checks']['goal_reached']
            assert metrics['steps'] == original['maximum_steps'] == 2400
            assert metrics['simulation_seconds'] > 0
            assert len(frames) == metrics['steps'] + 1
        else:
            assert not summary['passed'] and metrics['steps'] == metrics['simulation_seconds'] == 0
            assert summary['failure'].startswith('physics step failed: linear actuator response')
            assert frames[0]['position'] == frames[-1]['position'] and frames[0]['velocity'] == frames[-1]['velocity']
        results[name] = {'passed': summary['passed'], 'steps': metrics['steps'], 'seconds': metrics['simulation_seconds']}
    return results


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    q = json.loads((report / 'qualification.json').read_text())
    assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
    assert sha((report / 'outcomes.png').read_bytes()) == q['visualization_sha256']
    direct = {'lab-agent-body', 'lab-update-observation', 'lab-physics-admission',
              'lab-ground-physics', 'lab-procedural-hills', 'jolt-runtime'}
    with tarfile.open(report / 'evidence.tar.xz') as archive:
        manifest(archive)
        read = lambda name: archive.extractfile(name).read()
        for name, digest in q['sources_lf_sha256'].items():
            assert sha(read('source/' + name)) == digest
            if check_source:
                assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
        initial = json.loads(read('owner/initial-sources.json'))
        for name, digest in initial.items():
            assert sha(read('owner/initial-source/' + name)) == digest
        assert initial['test/lab/src/scenario.cpp'] == q['sources_lf_sha256']['test/lab/src/scenario.cpp']
        current = json.loads(read('source/config/navigation.schema.json'))
        previous = json.loads(subprocess.check_output(['git', 'show', q['base'] + ':config/navigation.schema.json'], cwd=root))
        added = [v for v in current['values'] if v['key'].startswith('runtime.labPhysics.')]
        assert len(added) == 5
        assert dict(current, values=[v for v in current['values'] if v not in added]) == previous
        namespace = {'__file__': str(root / 'tools/config/generate_navigation_config.py'), '__name__': 'retained_generator'}
        exec(compile(read('source/tools/config/generate_navigation_config.py'), 'retained_generator', 'exec'), namespace)
        for path, kind in namespace['OUTPUTS'].items():
            name = path.relative_to(root).as_posix()
            assert namespace['RENDERERS'][kind](previous).encode() == subprocess.check_output(['git', 'show', q['base'] + ':' + name], cwd=root).replace(b'\r\n', b'\n')
            if kind != 'ground_bounds':
                assert namespace['RENDERERS'][kind](current).encode() == read('source/' + name)
        assert read('source/config/numeric-defaults-baseline.json') == subprocess.check_output(['git', 'show', q['base'] + ':config/numeric-defaults-baseline.json'], cwd=root).replace(b'\r\n', b'\n')
        body_metrics(receipt(archive, 'owner/windows/', direct, python_count=12), final=False)
        body_metrics(receipt(archive, 'owner/windows-final/', direct, python_count=13))
        body_metrics(receipt(archive, 'owner/windows-agent/', {'lab-agent-body'}))
        body_metrics(receipt(archive, 'owner/windows-agent-recorded/', {'lab-agent-body'}), scalars=True)
        for prefix in ['owner/windows-composed/', 'owner/windows-composed-final/']:
            receipt(archive, prefix, {'lab-physics-admission'}, passed=False)
        decode_metrics(receipt(archive, 'owner/windows-composed-recording/', {'lab-physics-admission'}), composed=True)
        original = json.loads(read('source/test/lab/scenarios/procedural_hills.json'))
        windows = configured(read, 'cache/build/Windows/editor/test/lab/physics-admission-contracts/configured/', original)
        with nested(archive, 'owner/linux-evidence.tar.xz') as linux:
            body_metrics(receipt(linux, 'development/', direct, python_count=12), final=False)
            first = json.load(linux.extractfile('results.json'))
            assert first['stages']['3-cognitive']['exit'] == 1
            assert b'complexity of 26 (threshold 25)' in linux.extractfile('3-cognitive.log').read()
            assert all(first['stages'][str(i) + '-' + mode]['exit'] == 0 for i in range(3) for mode in ['strict', 'cognitive'])
            with nested(archive, 'owner/linux-final-evidence.tar.xz') as final:
                body_metrics(receipt(final, 'development/', direct, python_count=13))
                result = json.load(final.extractfile('results.json'))
                assert all(result['stages'][str(i) + '-' + mode]['exit'] == 0 for i in range(3) for mode in ['strict', 'cognitive'])
                for name in final.getnames():
                    if name.startswith(('outputs/flat/', 'outputs/artifacts/procedural_hills/')):
                        compare(linux.extractfile(name).read(), final.extractfile(name).read(), name)
                parent = report.parent / 'ground-contact-source-20261030'
                with tarfile.open(parent / 'evidence.tar.xz') as old:
                    with nested(old, 'owner/linux-evidence.tar.xz') as old_linux:
                        count = 0
                        for name in final.getnames():
                            if name.startswith(('outputs/flat/', 'outputs/artifacts/procedural_hills/')):
                                compare(old_linux.extractfile(name).read(), final.extractfile(name).read(), name)
                                count += 1
                        assert count == 17
                    pq = json.loads((parent / 'qualification.json').read_text())
                    assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
                    count = 0
                    for name, meta in q['cache_files'].items():
                        if '/ground-physics-contracts/' in name or '/artifacts/procedural_hills/' in name:
                            compare(old.extractfile(pq['cache_files'][name]['archive_name']).read(), read(meta['archive_name']), name)
                            count += 1
                    assert count == 17
        for name in ['linux-composed-evidence.tar.xz', 'linux-composed-final-evidence.tar.xz']:
            with nested(archive, 'owner/' + name) as failed:
                receipt(failed, 'development/', {'lab-physics-admission'}, passed=False)
                assert json.load(failed.extractfile('results.json'))['stages']['development']['exit'] == 1
        with nested(archive, 'owner/linux-composed-recording-evidence.tar.xz') as final:
            decode_metrics(receipt(final, 'development/', {'lab-physics-admission'}), composed=True)
            result = json.load(final.extractfile('results.json'))
            assert result['stages']['0-strict']['exit'] == result['stages']['0-cognitive']['exit'] == 0
            linux_results = configured(lambda n: final.extractfile(n).read(), 'outputs/admission/configured/', original)
            assert linux_results == windows
        for name in archive.getnames():
            if name.startswith('owner/linux-') and name.endswith('-evidence.tar.xz'):
                with nested(archive, name) as child:
                    result = json.load(child.extractfile('results.json'))
                    assert result['raw_bytes'] < 67108864
                    if 'metadata_restored' in result:
                        assert result['metadata_restored'] and result['tools_before'] == result['tools_after']
        for name, source in [('old_world.cpp', 'physics_world.cpp'), ('old_scenario.cpp', 'scenario.cpp')]:
            assert read('owner/' + name).replace(b'\r\n', b'\n') == subprocess.check_output(['git', 'show', q['base'] + ':test/lab/src/' + source], cwd=root).replace(b'\r\n', b'\n')
        red = json.loads(read('owner/red-results.json'))
        assert all(v['exit'] == (1 if name.endswith('-test') else 0) for name, v in red.items())
        assert b'mismatches=129' in read('owner/red-world-test.log')
        assert b'scenario loader must retain the explicit actuation choices' in read('owner/red-scenario-test.log')
        red_run = json.loads(read('owner/red-runner-output/zero-clamp/run/summary.json'))
        assert red_run['passed'] and red_run['metrics']['steps'] == 591 and red_run['metrics']['maximum_observed_speed'] == 5
        assert json.loads(read('owner/red-runner-output/zero-clamp/input.json'))['agent']['maximum_linear_velocity'] == 0
        parent = report.parent / 'ground-execution-gap-20261030'
        pq = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as old:
            for mode in [0, 7, 8]:
                names = [n for n in archive.getnames() if n.startswith('owner/mode-' + str(mode) + '/') and n.endswith('.csv')]
                assert len(names) == 12
                for name in names:
                    assert read(name) == old.extractfile(name).read(), name
        with nested(archive, 'owner/linux-replay-evidence.tar.xz') as replay:
            for mode, failures in [(0, 12), (7, 0), (8, 0)]:
                output = replay.extractfile('mode-' + str(mode) + '.log').read()
                assert ('barrier_failures=' + str(failures)).encode() in output
                assert len([n for n in replay.getnames() if n.startswith('mode-' + str(mode) + '/') and n.endswith('.csv')]) == 12
    print('Verified 5 shared defaults, 4 actuation categories, 4 composed journeys/OS, 6 direct CTests/OS, 13 Python tests/OS, retained red owners and historical physical captures.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
