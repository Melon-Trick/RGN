"""Authenticate the bounded native/Studio nominal-support regression evidence."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import sys
import tarfile
import xml.etree.ElementTree as ET


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    expanded = set()
    if recording:
        owner = Path(sys.argv[2]).resolve()
        assert owner.name == 'stopping-command-diagnostic-20261103'
        files = {}
        for path in sorted(owner.rglob('*')):
            assert not path.is_symlink()
            if path.is_file():
                files[path.relative_to(owner).as_posix()] = path.read_bytes()
    else:
        index = json.loads((report / 'archive.json').read_bytes())
        path = report / index['archive']
        assert path.stat().st_size == index['bytes'] and sha(path.read_bytes()) == index['sha256']
        files = {}
        with tarfile.open(path, 'r:xz') as archive:
            assert set(archive.getnames()) == {entry['member'] for entry in index['files'].values()}
            for name, entry in index['files'].items():
                raw = archive.extractfile(entry['member']).read()
                assert len(raw) == entry['stored_bytes'] and sha(raw) == entry['stored_sha256']
                files[name] = raw
                if entry['expanded_lzma']:
                    expanded.add(name)

    def data(name):
        return json.loads(files[name])

    def payload(name):
        return files[name] if name in expanded else lzma.decompress(files[name])

    expected = {'rgn.physical-intents', 'rgn.intent-preparation',
                'rgn.intent-forecast-replacement', 'rgn.prepared-avoidance-api',
                'rgn.editor-intent-step', 'rgn.editor-intent-step-stopping'}
    result = {}
    metric_rows = []
    for platform in ('windows', 'linux'):
        prefix = f'final-{platform}/'
        assert data(prefix + 'command.json')['returncode'] == 0
        regressions = [n for n in files if n.startswith(prefix + 'development/')
                       and n.endswith('/regression.json')]
        assert len(regressions) == 1
        regression = data(regressions[0])
        assert regression['passed'] and set(regression['selected_tests']) == expected
        assert all(stage['passed'] for stage in regression['stages'])
        junits = [n for n in files if n.startswith(prefix + 'development/')
                  and n.endswith('/tests.xml')]
        assert len(junits) == 1
        cases = ET.fromstring(files[junits[0]]).findall('.//testcase')
        assert {c.attrib['name'] for c in cases} == expected
        assert all(c.find('failure') is None and c.find('skipped') is None for c in cases)
        inputs = data(prefix + 'inputs.json')
        for name, digest in inputs.items():
            assert sha(files[prefix + 'source/' + name].replace(b'\r\n', b'\n')) == digest
        manifest = data(prefix + 'reports.json')
        assert not manifest['overrun'] and len(manifest['rows']) == 32
        totals = {'destination': 0, 'stopping': 0}
        for name, row in manifest['rows'].items():
            raw = payload(prefix + row['retained'])
            assert len(raw) == row['bytes'] and sha(raw) == row['sha256']
            capture = json.loads(raw)
            assert capture['navigation'] == 'succeeded' and not capture['error']
            assert capture['physics'] == 'not_simulated'
            if name.endswith('-sync.json'):
                totals['stopping' if name.startswith('intent-step-stopping-contracts/')
                       else 'destination'] += 1
        assert totals == {'destination': 8, 'stopping': 8}
        red = f'nominal-red-{platform}/'
        assert data(red + 'command.json')['returncode'] != 0
        assert b'unchanged nominal heading needs the same support preview' in files[red + 'native.log']
        build_logs = [n for n in files if n.startswith(red + 'development/') and n.endswith('/build.log')]
        assert len(build_logs) == 1
        assert b'motion_intent_step.cpp' in files[build_logs[0]]
        assert b'physical_intent_tests.cpp' in files[build_logs[0]]
        probe = files[f'admission-{platform}/native.log'].decode()
        assert 'last_requested=1 last_heading_supported=0' in probe
        assert 'full_valid=1 full_hold=1 full_step=0' in probe
        assert 'synchronous_refused tick=471' in probe
        result[platform] = {'tests': len(cases), 'journeys': totals,
                            'report_bytes': manifest['bytes'], 'images': data(prefix + 'images.json')}
        metric_rows.append([platform.title(), 'refus au pas 471', '8 / 8', '8 / 8'])

    rows = data('review-final/results.json')
    failures = [row for row in rows if row['returncode']]
    assert len(rows) == 6 and len(failures) == 1
    assert failures[0]['source'].endswith('physical_intent_tests.cpp')
    assert failures[0]['mode'] == 'cognitive'
    log = files['review-final/' + failures[0]['log']].decode()
    errors = [line for line in log.splitlines() if ': error: function ' in line]
    assert len(errors) == 1 and "'partialRequestedChangesRequireForecast'" in errors[0]
    assert 'complexity of 52' in errors[0]
    baseline = files['physical_intent_tests.baseline.cpp'].decode().replace('\r\n', '\n')
    source = files['final-windows/source/modules/rgn-engine/tests/physical_intent_tests.cpp'].decode()
    start = 'void partialRequestedChangesRequireForecast() {'
    before = baseline[baseline.index(start):baseline.index('void correctedCommandsRetainControllerContinuation()')]
    after = source[source.index(start):source.index('struct ContinuationAxes')]
    assert before == after
    result['inherited_cognitive_52_sha256'] = sha(before.encode())
    result['native_continuations'] = {'nominal': 18, 'corrected': 18}
    assert 'commandsRetainControllerContinuation(false);' in source
    assert 'commandsRetainControllerContinuation(true);' in source

    if recording:
        for name, digest in data('final-windows/inputs.json').items():
            current = report.parents[3] / name
            assert sha(current.read_bytes().replace(b'\r\n', b'\n')) == digest
        archive_path = report / 'evidence.tar.xz'
        entries = {}
        # Recompress complete raw captures together so repeated scene geometry shares
        # one dictionary. The JSON bytes and their producer hashes stay exact; only
        # redundant per-file LZMA wrappers are removed. For C compressed input bytes,
        # U expanded bytes and largest capture L: container traversal/copy O(C+U),
        # excluding allocation/reclamation and LZMA codec work; O(C+L) recording
        # storage plus codec buffers/dictionary D. Replay retains O(U) bytes.
        # No host callbacks or runtime cost. Measured archive reduction, with all
        # raw JSON producer hashes preserved: README.md, "Preuves et stockage".
        with tarfile.open(archive_path, 'w:xz', preset=7) as archive:
            for name, raw in files.items():
                expand = '/reports/' in name and name.endswith('.json.xz')
                stored = lzma.decompress(raw) if expand else raw
                member = name.removesuffix('.xz') if expand else name
                entries[name] = {'member': member, 'bytes': len(raw), 'sha256': sha(raw),
                                 'expanded_lzma': expand, 'stored_bytes': len(stored),
                                 'stored_sha256': sha(stored)}
                info = tarfile.TarInfo(member)
                info.size = len(stored)
                info.mtime = 0
                archive.addfile(info, io.BytesIO(stored))
        index = {'archive': archive_path.name, 'bytes': archive_path.stat().st_size,
                 'sha256': sha(archive_path.read_bytes()),
                 'files': entries}
        (report / 'archive.json').write_text(json.dumps(index, indent=2) + '\n', encoding='utf-8')
        (report / 'qualification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
        with (report / 'metrics.csv').open('w', encoding='utf-8', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(['Plateforme', 'Avant', 'Stopping après', 'Destination après'])
            writer.writerows(metric_rows)
    else:
        assert result == json.loads((report / 'qualification.json').read_bytes())
    print('Native nominal support: 6 tests and 16 Studio journeys per OS; inherited cognitive 52 retained.')


if __name__ == '__main__':
    main()
