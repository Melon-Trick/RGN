"""Authenticate public C/FFM journeys, complete frame equality and causal refusal."""
from pathlib import Path
from collections import defaultdict
import csv
import hashlib
import io
import json
import math
import re
import struct
import sys
import tarfile
import xml.etree.ElementTree as ET


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def float_bits(value):
    value = float(value)
    assert math.isfinite(value)
    return struct.pack('<f', value).hex()


def frames(raw, java):
    admission = {'NONE': 0, 'REACTIVE': 1, 'FORECAST': 2, 'RETAINED_FORECAST': 3}
    status = {'NOT_REQUESTED': 0, 'SUCCESS': 1, 'BUDGET_EXHAUSTED': 7, 'INTERRUPTED': 8}
    prefix = 'java_nominal_support' if java else 'c_nominal_support'
    result = []
    for text in re.findall('^' + prefix + r'=(.*)$', raw.decode(), re.M):
        row = text.strip().split(',')
        assert len(row) == 25
        result.append([int(row[0]), int(row[1]), float_bits(row[2]), int(row[3]), int(row[4]),
                       admission[row[5]] if java else int(row[5]),
                       status[row[6]] if java else int(row[6]), int(row[7]), int(row[8]),
                       [float_bits(value) for value in row[9:24]], int(row[24])])
    return result


def main():
    report = Path(__file__).resolve().parent
    recording = len(sys.argv) == 3 and sys.argv[1] == '--record'
    if recording:
        owner = Path(sys.argv[2]).resolve()
        assert owner.name == 'nominal-support-public-20261103'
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
            assert set(archive.getnames()) == set(index['files'])
            for name, entry in index['files'].items():
                raw = archive.extractfile(name).read()
                assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
                files[name] = raw

    def data(name):
        return json.loads(files[name])

    def find(prefix, suffix):
        names = [name for name in files if name.startswith(prefix) and name.endswith(suffix)]
        assert len(names) == 1, (prefix, suffix, names)
        return names[0]

    def library(images):
        return next(value['sha256'] for key, value in images.items()
                    if key.replace('\\', '/').endswith(('librgn_c.dll', 'librgn_c.so')))

    expected = {'rgn.avoidance-nominal-support-api', 'rgn.prepared-avoidance-api',
                'rgn.java-api-parity', 'rgn.java-import-style'}
    corpus_name = 'modules/rgn-java/src/test/resources/nominal-intent-support.csv'
    core_name = data('negative-control.json')['source']
    corpus = list(csv.DictReader(io.StringIO(files['final-windows/source/' + corpus_name].decode())))
    assert len(corpus) == 90
    cases = {(int(row['category']), int(row['axis']), float_bits(row['scale']), int(row['algorithm'])): row
             for row in corpus}
    assert len(cases) == 90 and {int(row['maximum_ticks']) for row in corpus} == {600}
    result = {'corpus_sha256': sha(files['final-windows/source/' + corpus_name]), 'platforms': {}}
    all_native = {}
    for platform in ['windows', 'linux']:
        prefix = f'final-{platform}/'
        assert data(prefix + 'command.json')['returncode'] == 0
        regression = data(find(prefix + 'development/', '/regression.json'))
        assert regression['passed'] and set(regression['selected_tests']) == expected
        assert regression['scopes'] == ['nominal-support-public', 'tools']
        assert regression['python_tests'] == ['test_development_scopes.py']
        assert all(stage['passed'] for stage in regression['stages'])
        assert b'Ran 23 tests' in files[find(prefix + 'development/', '/python-test_development_scopes.log')]
        junit = ET.fromstring(files[find(prefix + 'development/', '/tests.xml')]).findall('.//testcase')
        assert {case.attrib['name'] for case in junit} == expected
        assert all(case.find('failure') is None and case.find('skipped') is None for case in junit)
        build = files[find(prefix + 'development/', '/build.log')]
        assert b'motion_intent_step.cpp' in build and b'librgn_c' in build
        inputs = data(prefix + 'inputs.json')
        assert inputs[core_name] == data('negative-control.json')['published_sha256']
        for name, digest in inputs.items():
            assert sha(files[prefix + 'source/' + name].replace(b'\r\n', b'\n')) == digest
        java_prefix = f'java-final-{platform}/'
        java_command = data(java_prefix + 'command.json')
        assert java_command['returncode'] == 0
        assert '-PnativeTestMain=fr.vriege.rgn.JavaIntentPreparationTest' in java_command['command']
        assert library(data(prefix + 'images.json')) == library(java_command['inputs'])
        java_log = files[java_prefix + 'gradle.log']
        assert b'Java intent preparation: owning worker, affinity, borrow, cancellation, retain and exact admission passed' in java_log
        for name, entry in java_command['inputs'].items():
            if name.endswith(('.java', '.csv')):
                assert sha(files[java_prefix + 'source/' + name]) == entry['sha256']
                assert sha(files[java_prefix + 'source/' + name].replace(b'\r\n', b'\n')) == inputs[name]
        native_frames = frames(files[prefix + 'native.log'], False)
        java_frames = frames(java_log, True)
        assert native_frames == java_frames and len(native_frames) == 6060
        groups = defaultdict(list)
        for frame in native_frames:
            groups[tuple(frame[:4])].append(frame)
        assert set(groups) == set(cases)
        for key, group in groups.items():
            row = cases[key]
            assert [frame[4] for frame in group] == list(range(len(group)))
            assert group[0][5:7] == [int(row['admission']), int(row['status'])]
            assert all(frame[7] <= int(row['steps']) and frame[8] <= int(row['bytes']) for frame in group)
            if key[0] < 2:
                assert 1 < len(group) <= int(row['maximum_ticks'])
                assert group[-1][9][3:9] == [float_bits(0)] * 6
                assert all(frame[5] != 0 and frame[6] in [0, 1] for frame in group)
            else:
                assert len(group) == 1
        negative_prefix = f'negative-{platform}/'
        assert data(negative_prefix + 'command.json')['returncode'] != 0
        negative_regression = data(find(negative_prefix + 'development/', '/regression.json'))
        assert not negative_regression['passed']
        assert b'c_nominal_mismatch=0,0,0.1,0,1,0' in files[negative_prefix + 'native.log']
        assert data(negative_prefix + 'inputs.json')[core_name] == data('negative-control.json')['negative_sha256']
        negative_java_prefix = f'java-negative-{platform}/'
        negative_java = data(negative_java_prefix + 'command.json')
        assert negative_java['returncode'] != 0
        negative_log = files[negative_java_prefix + 'gradle.log']
        assert b'java.lang.AssertionError: nominal-support Case[category=0, axis=0, scale=0.1, algorithm=0' in negative_log
        assert b'admission=REACTIVE, status=NOT_REQUESTED' in negative_log
        assert library(negative_java['inputs']) == library(data(negative_prefix + 'images.json'))
        assert library(negative_java['inputs']) != library(java_command['inputs'])
        summary = {'cases': 90, 'categories': 5, 'journeys_at_rest': 36,
                   'frames': len(native_frames), 'ctests': len(junit), 'python_tests': 23,
                   'frames_sha256': sha(json.dumps(native_frames, separators=(',', ':')).encode())}
        result['platforms'][platform] = summary
        all_native[platform] = native_frames
    assert all_native['windows'] == all_native['linux']
    result['cross_platform_frames_identical'] = True
    review = data('review/results.json')
    assert len(review) == 2 and all(row['returncode'] == 0 for row in review)
    cpp_name = 'modules/rgn-engine/tests/avoidance_nominal_support_api_tests.cpp'
    assert all(row['lf_sha256'] == data('final-windows/inputs.json')[cpp_name] for row in review)
    assert all(not any('/modules/rgn-engine/internal' in arg for arg in row['command']) for row in review)
    formatting = data('format-java.json')
    assert len(formatting) == 2 and all(row['returncode'] == 0 and row['before_sha256'] == row['after_sha256'] for row in formatting)
    for row in formatting:
        assert b'IS CLEAN' in files['format-' + Path(row['source']).name + '.log']
    assert sha(files['published-core.cpp']) == data('negative-control.json')['published_sha256']

    if recording:
        for name, digest in data('final-windows/inputs.json').items():
            assert sha((report.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest
        assert sum(len(raw) for raw in files.values()) <= data('plan.json')['scratch_budget_bytes']
        archive_path = report / 'evidence.tar.xz'
        with tarfile.open(archive_path, 'w:xz', preset=7) as archive:
            for name, raw in files.items():
                info = tarfile.TarInfo(name)
                info.size = len(raw)
                info.mtime = 0
                archive.addfile(info, io.BytesIO(raw))
        index = {'archive': archive_path.name, 'bytes': archive_path.stat().st_size,
                 'sha256': sha(archive_path.read_bytes()),
                 'files': {name: {'bytes': len(raw), 'sha256': sha(raw)} for name, raw in files.items()}}
        for name, value in [('archive.json', index), ('qualification.json', result)]:
            (report / name).write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8', newline='\n')
        with (report / 'metrics.csv').open('w', encoding='utf-8', newline='') as output:
            writer = csv.writer(output, lineterminator='\n')
            writer.writerow(['Catégorie', 'C Windows', 'Java Windows', 'C Linux', 'Java Linux'])
            for label in ['Nominal biaisé', 'Nominal direct', 'Mémoire 1 octet', 'Prévision 1 pas', 'Annulation']:
                writer.writerow([label, '18 / 18', '18 / 18', '18 / 18', '18 / 18'])
    else:
        assert result == json.loads((report / 'qualification.json').read_bytes())
    print('Public support: 90 cases / 36 journeys / 6060 exact frames per port and OS; negative controls verified.')


if __name__ == '__main__':
    main()
