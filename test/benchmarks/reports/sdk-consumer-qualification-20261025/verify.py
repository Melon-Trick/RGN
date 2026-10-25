"""Independently check the installed-consumer evidence and its explicit scope."""
from pathlib import Path
import argparse
import hashlib
import json
import re
from zipfile import ZipFile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-source', action='store_true')
parser.add_argument('--check-build', action='store_true')
args = parser.parse_args()
here = Path(__file__).resolve().parent
root = here.parents[3]
sha = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((here/'qualification.json').read_text(encoding='utf-8'))
assert sha((here/'evidence.zip').read_bytes()) == q['archive_sha256']
expected = {
    'native/tests/cmake/sdk_consumer/main.cpp',
    'native/tests/cmake/sdk_consumer/world.cpp',
    'native/tests/consumer/main.cpp',
    'native/tests/consumer/c_api.c',
    'native/tests/consumer/plugin.c',
}
normal = lambda text: text.replace('\\', '/')
with ZipFile(here/'evidence.zip') as archive:
    assert archive.testzip() is None
    assert set(archive.namelist()) == set(q['members'])
    for name, record in q['members'].items():
        data = archive.read(name)
        assert len(data) == record['bytes'] and sha(data) == record['sha256'], name
    assert set(q['source_fingerprints']) >= expected
    for name, fingerprint in q['source_fingerprints'].items():
        assert sha(archive.read('sources/'+name)) == fingerprint, name
        if args.check_source:
            assert sha((root/name).read_bytes()) == fingerprint, name
    for host in ['windows', 'linux']:
        result = json.loads(archive.read(host+'/results.json'))
        assert result['passed'] and result['fingerprints'] == result['fingerprints_after']
        stages = {row['name']: row for row in result['stages']}
        required = {'configure-install-rules', 'install-sdk', 'configure-sdk', 'build-sdk',
                    'test-sdk', 'configure-consumer', 'build-consumer', 'rgn-consumer', 'rgn-c-consumer'}
        if host == 'linux':
            required |= {'sdk-strict-0', 'sdk-strict-1', 'consumer-strict-0',
                         'consumer-strict-1', 'consumer-strict-2'}
        assert set(stages) == required and len(stages) == len(result['stages'])
        for name, stage in stages.items():
            assert stage['exit_code'] == 0 and not stage.get('timeout'), (host, name)
            log = archive.read(host+'/'+name+'.log').decode('utf-8', errors='replace')
            if '-strict-' in name:
                assert not re.search(r'^.+:\d+:\d+: (?:error|warning):', log, re.M), name
                assert '--config-file=' in ' '.join(stage['command'])
                assert not any('warnings-as-errors' in x for x in stage['command'])
        recipes = []
        for project, count in [('sdk', 2), ('consumer', 3)]:
            rows = json.loads(archive.read(host+'/'+project+'-compile_commands.json'))
            assert len(rows) == count
            recipes.extend(rows)
        assert {normal(row['file']).split('/BeyondTheStars/', 1)[1] for row in recipes} == expected
        for row in recipes:
            command = normal(row['command'])
            assert normal(result['prefix'])+'/include' in command
            assert '/native/include' not in command and '/native/internal' not in command
            assert 'RGN_NATIVE_SOURCE_DIR' not in command
        for name in ['build-sdk', 'build-consumer']:
            command = stages[name]['command']
            assert command[command.index('--build')+1].endswith('installed-consumers-'+name[6:])
        tests = ET.fromstring(archive.read(host+'/sdk-tests.xml'))
        assert tests.attrib['tests'] == '2' and tests.attrib['failures'] == '0'
        assert {t.attrib['name'] for t in tests.findall('testcase')} == {'native-sdk-consumer', 'world-sdk-consumer'}
        assert all(t.attrib['status'] == 'run' and t.find('failure') is None
                   and t.find('skipped') is None for t in tests.findall('testcase'))
        installed = {normal(name): record for name, record in result['installed_files'].items()}
        extra = json.loads(archive.read(host+'/verification-extra.json'))
        for project in ['sdk', 'consumer']:
            assert b'no work to do' in archive.read(host+'/reuse-installed-consumers-'+project+'.log')
        products = {name: value for name, value in extra['products'].items() if '/CompilerId' not in name}
        assert len(products) == 10
        assert sum(name.endswith(('.o', '.obj')) for name in products) == 5
        headers = {name: record for name, record in installed.items() if name.endswith('.h')}
        assert len(headers) == 193
        for name, record in headers.items():
            assert record['sha256'] == q['public_headers']['native/'+name], name
        if args.check_build:
            for name, fingerprint in result['fingerprints_after'].items():
                if normal(name).startswith('build/'):
                    assert sha((root/normal(name)).read_bytes()) == fingerprint, name
            for name, record in installed.items():
                if name not in extra['installed_links']:
                    prefix = root/normal(result['prefix']).split('/BeyondTheStars/', 1)[1]
                    assert sha((prefix/name).read_bytes()) == record['sha256'], name
            for name, record in extra['products'].items():
                assert sha((root/name).read_bytes()) == record['sha256'], name
    for name, fingerprint in q['retirement'].items():
        assert sha((here/name).read_bytes()) == fingerprint
    linux = json.loads((here/'retirement-linux.json').read_text(encoding='utf-8'))
    assert linux['removed'] and linux['bytes'] == q['storage']['linux_retired_bytes']
    assert len(linux['files']) == len([n for n in q['members'] if n.startswith('linux/')])
    for name, value in linux['files'].items():
        assert value == q['members']['linux/'+name]
    windows = json.loads((here/'retirement-windows.json').read_text(encoding='utf-8'))
    assert len(windows) == 3 and all(row['removed'] for row in windows)
    for row in windows:
        owner = normal(row['path']).rsplit('/', 1)[1]
        for value in row['files']:
            name = value['path'] if owner == 'evidence-input' else owner+'/'+value['path']
            assert {k:v for k,v in value.items() if k != 'path'} == q['members'][name]
    assert sum(v['bytes'] for row in windows for v in row['files']) == q['storage']['windows_retired_bytes']
assert sha((here/'retirement-recovery.py').read_bytes()) == q['retirement_recovery']['producer_sha256']
assert q['retirement_recovery']['initial_exit_code'] == 1 and q['retirement_recovery']['final_exit_code'] == 0
assert q['source_changes'] == [] and q['strict_files'] == 5
assert q['runtime_journeys_per_host'] == 4 and q['remaining_outside_main_database'] == 6
assert sha((here/'documentation-feedback.json').read_bytes()) == q['documentation_feedback_sha256']
feedback = json.loads((here/'documentation-feedback.json').read_text(encoding='utf-8'))
assert feedback['passed'] and feedback['scopes'] == ['docs']
assert all(stage['passed'] for stage in feedback['stages'])
print('Verified: five installed-consumer sources; five Linux strict recipes; four runtime journeys per host; unchanged SDK; six optional sources remain.')
