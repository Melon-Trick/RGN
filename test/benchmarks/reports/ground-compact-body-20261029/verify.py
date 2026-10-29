"""Recheck retained Lab body evidence without running navigation or a build."""
import argparse
import hashlib
import io
import json
import math
from pathlib import Path
import re
import tarfile


def sha(value):
    return hashlib.sha256(value).hexdigest()


def manifest(archive):
    values = json.loads(archive.extractfile('MANIFEST.json').read())
    assert set(archive.getnames()) == set(values) | {'MANIFEST.json'}
    for name, expected in values.items():
        data = archive.extractfile(name).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
    return values


def body_log(text):
    assert 'nonfinite_agent_refusals=18' in text
    assert 'physical_body_variants=18 holds=576 invalid_step_refusals=72' in text
    observations = []
    for line in text.splitlines():
        if not line.startswith('body_settle '):
            continue
        values = dict(token.split('=') for token in line.split()[1:])
        position = [float(x) for x in values['p'].split(',')]
        velocity = [float(x) for x in values['v'].split(',')]
        scale, half = float(values['scale']), float(values['half_height'])
        assert all(math.isfinite(x) for x in position + velocity)
        assert velocity == [0, 0, 0] and values['active'] == '0'
        assert int(values['floor_contacts']) > 0 and values['obstacle_contacts'] == '0'
        assert abs(position[2] - (.25 * scale + half)) <= .05 * scale
        assert int(values['tick']) < 3600  # unchanged Scenario default, not a runtime override
        observations.append(values)
    assert len(observations) == 36
    assert sum(float(x['half_height']) == 0 for x in observations) == 12
    return observations


def verify(folder, check_source=False):
    q = json.loads((folder/'qualification.json').read_text())
    packed = (folder/'evidence.tar.xz').read_bytes()
    assert sha(packed) == q['archive_sha256'] and len(packed) == q['archive_bytes']
    reference = folder/'../ground-exact-anchors-20261029/evidence.tar.xz'
    assert sha(reference.read_bytes()) == q['parent_archive_sha256']
    with tarfile.open(fileobj=io.BytesIO(packed)) as a, tarfile.open(reference) as parent:
        names = manifest(a)
        data = lambda n: a.extractfile(n).read()
        for name, expected in q['source_sha256_lf'].items():
            assert sha(data('source/'+name).replace(b'\r\n', b'\n')) == expected, name
        windows = json.loads(data(q['windows_receipt']))
        assert windows['passed'] and sorted(windows['selected_tests']) == q['selected_tests']
        final = json.loads(data(q['windows_final_body_receipt']))
        assert final['passed'] and final['selected_tests'] == ['rgn.lab-agent-body']
        body_log(data('owner/windows-import-LastTest.log').decode())
        red = json.loads(data(q['red_receipt']))
        assert not red['passed']
        assert 'nonfinite agent values must refuse' in data(q['red_tests_log']).decode()
        files = [n for n in names if n.startswith('windows/flat/') and n.endswith('.csv')]
        assert len(files) == 12
        for name in files:
            assert data(name) == parent.extractfile(name).read()
        with tarfile.open(fileobj=io.BytesIO(data('owner/linux-first.tar.xz'))) as linux, \
                tarfile.open(fileobj=io.BytesIO(parent.extractfile('owner/linux-final.tar.xz').read())) as old_linux:
            manifest(linux)
            receipt = json.loads(linux.extractfile(q['linux_receipt']).read())
            assert receipt['passed'] and sorted(receipt['selected_tests']) == q['selected_tests']
            body_log(linux.extractfile('LastTest.log').read().decode())
            files = [n for n in linux.getnames() if n.startswith('outputs/flat/') and n.endswith('.csv')]
            assert len(files) == 12
            for name in files:
                assert linux.extractfile(name).read() == old_linux.extractfile(name).read()
            results = json.loads(linux.extractfile('results.json').read())
            assert all(v['exit'] == 0 for k, v in results.items() if k != '2-final-strict')
            assert results['2-final-strict']['exit'] == 1
            assert 'no header providing "rgn::dot" is directly included' in linux.extractfile('2-final-strict.log').read().decode()
            # A nonzero cognitive command is an unresolved finding, never a green gate.
            for label in ['0', '1']:
                text = linux.extractfile(label+'-final-cognitive.log').read().decode()
                findings = re.findall(r'function .* has cognitive complexity of \d+', text)
                assert findings == q['cognitive_findings'][label]
        with tarfile.open(fileobj=io.BytesIO(data('owner/linux-final.tar.xz'))) as linux:
            manifest(linux)
            receipt = json.loads(linux.extractfile(q['linux_final_body_receipt']).read())
            assert receipt['passed'] and receipt['selected_tests'] == ['rgn.lab-agent-body']
            body_log(linux.extractfile('LastTest.log').read().decode())
            assert all(v['exit'] == 0 for v in json.loads(linux.extractfile('results.json').read()).values())
            findings = re.findall(r'function .* has cognitive complexity of \d+', linux.extractfile('2-final-cognitive.log').read().decode())
            assert findings == q['cognitive_findings']['2']
        for prefix in ['windows/artifacts/procedural_hills/']:
            summary = json.loads(data(prefix+'summary.json'))
            assert all(summary['checks'].values()) and not summary['failure']
    if check_source:
        for name, expected in q['source_sha256_lf'].items():
            assert sha((folder.parents[3]/name).read_bytes().replace(b'\r\n',b'\n')) == expected, name
    print('Three direct Lab tests/OS;18 input refusals;18 body journeys/576 holds/72 step refusals per OS;12 flat CSVs/OS identical.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, parser.parse_args().check_source)
