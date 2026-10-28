"""Verify this dated, scoped numerical repair; no implicit global qualification."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d / 'qualification.json').read_text())
    assert sha((d / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(d / 'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, v in manifest.items():
            b = z.read(name)
            assert len(b) == v['bytes'] and sha(b) == v['sha256'], name
        def obj(name):
            return json.loads(z.read(name))
        def cases(receipt):
            return list(ET.fromstring(z.read(str(Path(receipt).with_name('tests.xml')).replace('\\', '/'))).iter('testcase'))
        expected = {'rgn.velocity-envelope', 'rgn.ground-jump-journey',
                    'rgn.provider-link-motion', 'rgn.ground-motion-corpus',
                    'rgn.controller-lookahead', 'rgn.controller-lookahead.hermite',
                    'rgn.controller-lookahead.catmull', 'rgn.controller-lookahead.natural'}
        paths = q['development_receipts']
        linux = obj(paths['qualified-linux/development'])
        assert linux['passed'] and set(linux['selected_tests']) == expected
        assert len(cases(paths['qualified-linux/development'])) == 8
        assert all(v.find('failure') is None for v in cases(paths['qualified-linux/development']))
        windows = obj(paths['qualified-windows'])
        assert windows['passed'] is False
        failures = [v.get('name') for v in cases(paths['qualified-windows']) if v.find('failure') is not None]
        assert failures == ['rgn.ground-jump-journey']
        for key in ['final-actions-windows', 'final-actions-linux/development']:
            result = obj(paths[key])
            assert result['passed'] and result['tests'] == 2
            assert all(v['passed'] and v['exit_code'] == 0 for v in result['stages'])
            assert {v.get('name') for v in cases(paths[key])} == {'rgn.ground-jump-journey', 'rgn.provider-link-motion'}
            assert all(v.find('failure') is None for v in cases(paths[key]))
        red = obj(paths['nadir-red-windows'])
        assert red['passed'] is False and red['selected_tests'] == ['rgn.velocity-envelope']
        assert len([v for v in cases(paths['nadir-red-windows']) if v.find('failure') is not None]) == 1
        for v in obj('scratch/policy-provenance.json'):
            assert sha(z.read('scratch/' + v['policy'])) == v['sha256']
            assert obj('scratch/' + v['report'])['policy_sha256'] == v['sha256']
        trace = gzip.decompress(z.read('scratch/control-linux/commands.bin.gz'))
        assert len(trace) == q['trace']['bytes'] == 65088
        assert sha(trace) == q['trace']['sha256']
        assert obj('scratch/control-windows.json')['trace']['sha256'] == sha(trace)
        control = obj('scratch/control-linux/regression.json')
        assert control['passed'] and all(v['passed'] for v in control['stages'])
        assert all(v['timing']['passed'] for v in control['benchmarks'].values())
        memory = z.read('scratch/control-linux/memcheck.log')
        assert b'330 allocs, 330 frees, 80,448 bytes' in memory
        assert b'in use at exit: 0 bytes in 0 blocks' in memory and b'ERROR SUMMARY: 0 errors' in memory
        assert b'141,358,170' in z.read('scratch/control-linux/callgrind.log')
        for name in ['scratch/review-qualified-linux/result.json', 'scratch/final-actions-linux/result.json']:
            assert all(v['exit_code'] == 0 for v in obj(name)['runs'])
        for platform in ['windows', 'linux']:
            delta = obj('scratch/' + platform + '-sdk-delta.json')
            assert delta['before_count'] == delta['after_count'] == 429
            assert len(delta['changed']) == 3 and not delta['added'] and not delta['removed']
        assert obj('scratch/sdk-final-confirmation.json')['sdk_identical_after_final_fixture']
        h = 'native/internal/rgn/motion/constraints/kinematic_velocity_bounds.h'
        before = z.read('before/' + h).replace(b'\r\n', b'\n')
        after = z.read('after/' + h).replace(b'\r\n', b'\n')
        marker = b'inline bool permitsKinematicVelocity'
        assert before[before.index(marker):] == after[after.index(marker):]
        for name, digest in q['source_sha256'].items():
            assert sha(z.read('after/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((d.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest
        if check_source:
            for name, digest in obj('public-identities.json').items():
                assert sha((d.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest
    print('jerk-rest-overlap: targeted receipts, red control, exact traces, memory/profile and SDK delta verified')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--check-source', action='store_true')
    verify(p.parse_args().check_source)
