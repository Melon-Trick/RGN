"""Authenticate the causal allocation sweeps and the shared publication slice."""
from pathlib import Path
import hashlib
import io
import json
import lzma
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

    def rows(phase, platform, label):
        log = files[f'{phase}-{platform}/native.log'].decode().replace('\r\n', '\n')
        return [{k: int(v) for k, v in re.findall(r'(\w+)=(\d+)', line)}
                for line in log.splitlines() if line.startswith(label + ' ')]

    def tests(phase, platform):
        prefix = f'{phase}-{platform}/development/'
        names = [n for n in files if n.startswith(prefix) and n.endswith('/tests.xml')]
        assert len(names) == 1
        return {e.attrib['name']: e.find('failure') is None and e.find('skipped') is None
                for e in ET.fromstring(files[names[0]]).findall('.//testcase')}

    timings = {'/agents/*/query_ms', '/build_ms', '/build_phases_ms/agent_worlds',
               '/build_phases_ms/collision', '/build_phases_ms/debug', '/build_phases_ms/ground',
               '/build_phases_ms/planning', '/build_phases_ms/volume', '/build_phases_ms/world',
               '/formation/calculation_ms', '/ground_stages_ns/detail', '/ground_stages_ns/links',
               '/ground_stages_ns/raster', '/ground_stages_ns/regions', '/last_audit_ms', '/last_step_ms'}
    workspace = {'/actor_frame_publication/committed_frames',
                 '/actor_frame_publication/staging_bytes', '/actor_frame_publication/workspace_present'}

    def normalize(value, path=''):
        if isinstance(value, dict):
            return {k: normalize(v, path + '/' + k) for k, v in value.items()
                    if path + '/' + k not in timings | workspace}
        if isinstance(value, list):
            return [normalize(v, path + '/*') for v in value]
        return value

    def artifacts(phase, platform):
        prefix = f'{phase}-{platform}/'
        result = {}
        with tarfile.open(fileobj=io.BytesIO(files[prefix + 'artifacts.tar.xz']), mode='r:xz') as stream:
            for name, entry in data(prefix + 'artifacts.json').items():
                raw = stream.extractfile(name).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
                result[name] = raw
        return result

    result = {}
    for platform in ('windows', 'linux'):
        prefix = f'final-{platform}/'
        reports = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/regression.json')]
        assert len(reports) == 1
        regression = data(reports[0])
        assert regression['scopes'] == ['studio-formation-publication']
        expected = {'rgn.editor-moving-formations', 'rgn.editor-actor-frame', 'rgn.editor-actor-motion',
                    'rgn.editor-frame-recording', 'rgn.editor-intent-step', 'rgn.editor-intent-step-stopping'}
        assert set(regression['selected_tests']) == expected
        legacy = tests('legacy-stopping', platform)
        current = tests('final', platform)
        assert set(legacy) == {'rgn.editor-intent-step-stopping'} and set(current) == expected
        assert current['rgn.editor-intent-step-stopping'] == legacy['rgn.editor-intent-step-stopping']
        assert all(v for k, v in current.items() if k != 'rgn.editor-intent-step-stopping')
        assert regression['passed'] == all(current.values())
        assert all(s['passed'] for s in regression['stages'] if s['name'] != 'tests')
        assert (data(prefix + 'command.json')['returncode'] == 0) == all(current.values())
        inputs = data(prefix + 'inputs.json')
        for name, digest in inputs.items():
            assert sha(files[prefix + 'source/' + name].replace(b'\r\n', b'\n')) == digest
        build_logs = [n for n in files if n.startswith(prefix + 'development/') and n.endswith('/build.log')]
        assert len(build_logs) == 1
        for name in ('runner_moving_formation.cpp', 'frame_publication.cpp', 'moving_formation_tests.cpp'):
            assert name.encode() in files[build_logs[0]]
        red = rows('red', platform, 'studio_formation_allocation')
        final = rows('final', platform, 'studio_formation_allocation')
        assert len(red) == len(final) == 15
        expected_rows = {(c, v) for c in range(5) for v in range(3)}
        assert {(r['category'], r['variant']) for r in red} == expected_rows
        assert {(r['category'], r['variant']) for r in final} == expected_rows
        assert data(f'red-{platform}/command.json')['returncode'] != 0
        assert all(r['exhausted'] and r['injected'] and r['refused'] for r in red + final)
        assert all(r['partial'] > 0 for r in red if r['category'] < 4)
        assert all(r['partial'] == 0 for r in final)
        assert all(r['injected'] == r['refused'] + r['committed'] for r in final)
        assert all(0 <= r['post_commit_refused'] <= r['committed'] for r in final)
        for name, digest in data('red-production.json').items():
            assert data(f'red-{platform}/inputs.json')[name] == digest
            assert data(f'legacy-stopping-{platform}/inputs.json')[name] == digest
        terminal = rows('final', platform, 'Studio_terminal_publication')
        assert terminal == [dict(categories=5, variants=15, committed=3, sync_refused=3,
                                 sync_exceptions=3, trace_refused=3, metadata_refused=3)]
        retained_refusals = []
        for phase in ('legacy-stopping', 'final'):
            phase_prefix = f'{phase}-{platform}/'
            manifest = data(phase_prefix + 'component-files.json')
            originals = [r for r in manifest['rows'] if 'retained' in r]
            assert len(originals) == 1
            row = originals[0]
            raw = lzma.decompress(files[phase_prefix + row['retained']])
            assert len(raw) == row['bytes'] and sha(raw) == row['sha256']
            refusal = json.loads(raw)
            assert refusal['steps'] == 471 and refusal['verdict'] == 'failed'
            assert refusal['agents'][1]['first_failure']['code'] == 'invalid_command'
            assert refusal['agents'][1]['first_failure']['explanation'] == 'Commande invalide'
            log = files[phase_prefix + 'native.log'].decode()
            assert 'avoidance-patrols-1-0-1 synchronous_refused tick=471 seconds=7.85' in log
            retained_refusals.append(refusal)
        assert normalize(retained_refusals[0]) == normalize(retained_refusals[1])
        assert retained_refusals[0]['actor_frame_publication'] == retained_refusals[1]['actor_frame_publication']
        progress = rows('final', platform, 'studio_formation_progress')
        assert progress == rows('reference', platform, 'studio_formation_progress')
        before, after = [artifacts(phase, platform) for phase in ('reference', 'final')]
        assert set(before) == set(after) and len(before) == 43
        publications = []
        for name in before:
            if name.endswith('.csv'):
                assert before[name] == after[name], name
                continue
            old, new = json.loads(before[name]), json.loads(after[name])
            assert normalize(old) == normalize(new), name
            if 'actor_frame_publication' in new:
                facts = new['actor_frame_publication']
                assert facts['committed_frames'] == new['steps']
                assert facts['workspace_present'] == (new['steps'] > 0)
                assert (facts['staging_bytes'] > 0) == facts['workspace_present']
                assert not facts['ledger_enabled']
                assert facts['maximum_workspace_bytes'] == old['actor_frame_publication']['maximum_workspace_bytes']
                if facts['workspace_present']:
                    assert facts['maximum_workspace_bytes'] == 0
                publications.append(dict(file=name, facts=facts, steps=new['steps']))
        result[platform] = dict(inputs=inputs, red=red, final=final, progress=progress,
                                tests=current, legacy_stopping=legacy,
                                publications=publications, historical_files=43,
                                exact_csv=4, compared_json=39, native_tests=6)
    assert result['windows']['inputs'] == result['linux']['inputs']
    assert result['windows']['progress'] == result['linux']['progress']
    for row in data('final-draft.json'):
        assert row['sha256'] == result['windows']['inputs'][row['source']]
    for name, digest in data('consumer-inputs.json').items():
        assert sha(files['consumer-inputs/' + name].replace(b'\r\n', b'\n')) == digest
        assert result['windows']['inputs'][name] == digest
    for platform, count in [('windows', 68), ('linux', 92)]:
        retirement = data('component-retirement-' + platform + '.json')
        assert len(retirement['rows']) == count
        assert all(row.get('retired') for row in retirement['rows'])
    formats, reviews = data('format.json'), data('review-final/results.json')
    assert len(formats) == 6 and len(reviews) == 12
    for row in formats + reviews:
        assert row['lf_sha256'] == result['windows']['inputs'][row['source']]
        if row.get('returncode', 0):
            assert row['source'] == 'modules/rgn-studio/src/runner_moving_formation.cpp'
            assert row['mode'] == 'cognitive'
            log = files['review-final/' + row['log']].decode()
            errors = [line for line in log.splitlines() if 'error:' in line]
            assert len(errors) == 1 and "function 'prepareMovingFormation' has cognitive complexity of 35" in errors[0]
    producer = 'modules/rgn-studio/src/runner_moving_formation.cpp'
    def preparation(raw):
        text = raw.decode().replace('\r\n', '\n')
        part = text[text.index('bool Runner::prepareMovingFormation('):text.index('bool Runner::stepMovingFormation(')]
        return part
    assert preparation(files['red-windows/source/' + producer]) == preparation(files['final-windows/source/' + producer])
    assert "function 'prepareMovingFormation' has cognitive complexity of 35" in files['baseline-cognitive.log'].decode()
    if recording:
        (owner / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n',
                                                 encoding='utf-8', newline='\n')
    else:
        assert data('qualification.json') == result
        storage = json.loads((report / 'storage.json').read_bytes())
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print('Shared publication: 15 causal sweeps and 15 terminal compositions per OS; 5/6 direct CTests pass, inherited stopping refusal retained.')


if __name__ == '__main__':
    main()
