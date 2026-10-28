"""Verify the dated graph owner fix and selected native/C/Java journeys."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d/'qualification.json').read_text())
    assert sha((d/'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(d/'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for n, v in manifest.items():
            b = z.read(n)
            assert len(b) == v['bytes'] and sha(b) == v['sha256'], n
        def obj(n):
            return json.loads(z.read(n))
        for key, n in q['native_receipts'].items():
            result = obj(n)
            assert result['passed'] and all(v['passed'] for v in result['stages']), key
            expected = {'rgn.multi-domain', 'rgn.multi-domain-publication'}
            if key != 'final-windows':
                expected.add('rgn.c-api-ground-jump-journey')
            assert set(result['selected_tests']) == expected
            xml = str(Path(n).with_name('tests.xml')).replace('\\', '/')
            cases = list(ET.fromstring(z.read(xml)).iter('testcase'))
            assert len(cases) == len(expected) and all(v.find('failure') is None for v in cases)
            if key != 'final-windows':
                case = next(v for v in cases if v.get('name') == 'rgn.c-api-ground-jump-journey')
                assert 'opaque_c_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24' in case.find('system-out').text
        for key, n in q['java_receipts'].items():
            result = obj(n)
            failed = key in {'java-windows', 'java-windows-replay'}
            expected = 1 if failed else 0  # Gradle wrapper, not the nested Java process.
            assert result['exit_code'] == expected, key
            assert '-PnativeTestMain=fr.vriege.rgn.JavaGroundJumpJourneyTest' in result['command']
            output = z.read(str(Path(n).with_name('stdout.log')).replace('\\', '/'))
            assert b'java_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24' in output
            if failed:
                error = z.read(str(Path(n).with_name('stderr.log')).replace('\\', '/'))
                assert b'-1073740940 (NTSTATUS 0xC0000374)' in error
            else:
                assert b'BUILD SUCCESSFUL' in output
        debug = z.read('scratch/java-gdb-object/stdout.log')
        assert b'std::vector<rgn::MultiDomainPlanner const*' in debug and b'feeefeeefeeefeee' in debug
        assert b'__dyn_tls_pthread' in debug
        assert all(v['exit_code'] == 0 for v in obj('scratch/final-linux/result.json')['runs'])
        assert all(v['exit_code'] == 0 for v in obj('scratch/c-linux-qualified/result.json')['runs'] if v['name'] != 'development')
        assert obj('scratch/java-imports.json')['passed']
        assert z.read('before/config/navigation.schema.json').replace(b'\r\n', b'\n') == z.read('after/config/navigation.schema.json').replace(b'\r\n', b'\n')
        memory = z.read('scratch/final-linux/memory.stderr')
        assert b'in use at exit: 0 bytes in 0 blocks' in memory and b'ERROR SUMMARY: 0 errors' in memory
        for v in obj('scratch/policy-provenance.json'):
            assert sha(z.read('scratch/'+v['policy'])) == v['sha256']
            assert obj('scratch/'+v['receipt'])['policy_sha256'] == v['sha256']
        for platform in ['windows', 'linux']:
            delta = obj('scratch/'+platform+'-sdk-delta.json')
            assert delta['before_count'] == delta['after_count'] == 429
            assert len(delta['changed']) == 1 and delta['changed'][0].startswith('multi_domain_planner.cpp')
            assert not delta['added'] and not delta['removed']
        for n, digest in q['source_sha256'].items():
            assert sha(z.read('after/'+n).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((d.parents[3]/n).read_bytes().replace(b'\r\n', b'\n')) == digest
        if check_source:
            for n, digest in obj('scratch/public-identities.json').items():
                assert sha((d.parents[3]/n).read_bytes().replace(b'\r\n', b'\n')) == digest
    print('graph-thread-lifetime: red shutdown, native/C/Java scope, reviews, memory and SDK delta verified')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--check-source', action='store_true')
    verify(p.parse_args().check_source)
