"""Verify actual recipes, unchanged sources and retained red runtime contracts."""
from collections import Counter
from pathlib import Path
import argparse
import hashlib
import json
import lzma
import re
from zipfile import ZipFile

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-source',action='store_true')
parser.add_argument('--check-build',action='store_true')
args=parser.parse_args()
here=Path(__file__).resolve().parent;root=here.parents[3]
sha=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((here/'qualification.json').read_text(encoding='utf-8'))
assert sha((here/'evidence.zip').read_bytes())==q['archive_sha256']
assert sha((here/'refusals.png').read_bytes())==q['image_sha256']
manifest_data=(here/'baseline-manifest.json.xz').read_bytes()
assert sha(manifest_data)==q['baseline']['manifest_sha256']
manifest_data=lzma.decompress(manifest_data)
assert sha(manifest_data)==q['baseline']['source_manifest_sha256']
manifest=json.loads(manifest_data)
assert len(manifest['fingerprints'])==q['baseline']['fingerprints']==1781
if args.check_source:
    for name,fingerprint in manifest['fingerprints'].items():
        assert name.startswith(('native/','test/lab/','test/benchmarks/src/'))
        assert sha((root/name).read_bytes())==fingerprint,name
for control in q['baseline']['controls']:
    assert control['exit_code']==control['expected_exit_code']
    compressed=(here/control['compressed_log']).read_bytes()
    assert sha(compressed)==control['compressed_sha256']
    assert sha(lzma.decompress(compressed))==control['log_sha256']
normal=lambda text:text.replace('\\','/')
relative=lambda text:normal(text).split('/BeyondTheStars/',1)[1]
with ZipFile(here/'evidence.zip') as archive:
    assert archive.testzip() is None and set(archive.namelist())==set(q['members'])
    for name,value in q['members'].items():
        data=archive.read(name)
        assert len(data)==value['bytes'] and sha(data)==value['sha256'],name
    read=lambda name:json.loads(archive.read(name))
    owned=lambda row:bool(re.search(r'/((?:native/(?:src|tests|benchmarks|tools)|test/(?:lab|benchmarks)/src)/.+)$',normal(row['file'])))
    old=read('previous-compile_commands.json');current=read('current-compile_commands.json')
    assert sha(archive.read('previous-compile_commands.json'))==manifest['database_sha256']
    assert sha(archive.read('source-before/.clang-tidy'))==manifest['config_sha256']
    counter=lambda rows:Counter(json.dumps(row,sort_keys=True) for row in rows if owned(row))
    before,after=counter(old),counter(current)
    assert sum(before.values())==843 and sum(after.values())==852 and not before-after
    assert sum((after-before).values())==9
    assert len({row['file'] for row in current if owned(row)})==820
    initial=read('initial/linux/results.json')
    assert initial['passed'] and not initial['source_changes'] and len(initial['strict'])==9
    recipes=0;sources=set()
    for row in initial['strict']:
        assert row['exit_code']==0 and not row.get('timeout')
        text=archive.read('initial/linux/'+row['name']+'.log').decode('utf-8')
        assert not re.search(r'^.+:\d+:\d+: (?:error|warning):',text,re.M)
        command=row['command']
        assert '--quiet' in command and not any('warnings-as-errors' in part for part in command)
        assert any(part.endswith('/.clang-tidy') and part.startswith('--config-file=') for part in command)
        count=sum(r['file']==row['source'] for r in current)
        assert count in {1,2}
        if count>1:
            markers=re.findall(r'\(([0-9]+)/([0-9]+)\) Processing file',text)
            assert {(int(i),int(n)) for i,n in markers}=={(i,count) for i in range(1,count+1)}
        recipes+=count;sources.add(relative(row['source']))
    assert len(sources)==9 and recipes==12
    assert sha(archive.read('source-before/.clang-tidy'))==q['root_policy_sha256']
    for name,fingerprint in q['source_fingerprints'].items():
        assert sha(archive.read('source-before/'+name))==fingerprint,name
        if args.check_source:assert sha((root/name).read_bytes())==fingerprint,name
    for name in ['AGENTS.md','docs/storage_lifecycle.md']:
        if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==archive.read('source-after/'+name).replace(b'\r\n',b'\n'),name
    assert (here/'render.py').read_bytes().replace(b'\r\n',b'\n')==archive.read('source-after/tools/visualization/render_lab_contracts.py').replace(b'\r\n',b'\n')
    for host in ['windows','linux']:
        record=read('contracts/'+host+'/results.json')
        catalog={row['name']:row for row in read('contracts/'+host+'/catalog.json')['tests']}
        assert len(record['tests'])==13 and len({r['name'] for r in record['tests']})==13
        assert not record['passed'] and sum(r['exit_code']==0 for r in record['tests'])==10
        red={r['name'] for r in record['tests'] if r['exit_code']!=0}
        assert red==set(q['runtime'][host]['failures']) and len(red)==3
        for row in record['tests']:
            assert row['exit_code'] in {0,1} and not row.get('timeout')
            props={p['name']:p['value'] for p in catalog[row['name']]['properties']}
            assert props==row['properties'] and props['TIMEOUT']==60
            assert set(props)<={'TIMEOUT','LABELS','WORKING_DIRECTORY'}
            command=list(row['original_command'])
            assert command==catalog[row['name']]['command']
            if host=='linux':command[command.index('--output')+1]=row['command'][command.index('--output')+1]
            assert command==row['command']
            if host=='linux':assert command[command.index('--output')+1].startswith('/tmp/rgn-lab-contracts-')
            if row['name'].startswith('rgn.lab-'):
                summary=read('contracts/'+host+'/artifacts/'+row['name']+'/summary.json')
                assert summary['checks']['goal_reached'] and summary['checks']['collision_free']
                assert summary['checks']['physics_finite'] and summary['checks']['navigation_volume_containment']
                assert summary['passed']==(row['exit_code']==0)
                if row['name'] in red:
                    expected=q['runtime'][host]['failures'][row['name']]
                    assert all(summary[key]==expected[key] for key in ['failure','checks','metrics','expectations'])
                    failed={key for key,value in summary['checks'].items() if not value}
                    assert failed in [{'clearance_meets_expectation'},{'failed_replans_within_limit'}]
        extra=read('initial/'+host+'/supplement/results.json')
        if host=='linux':assert extra['analyzer_version']==manifest['tool']
        assert len(extra['products'])==11 and extra['exit_code']==0
        assert extra['command'][0]==extra['cached_cmake']
        assert b'no work to do' in archive.read('initial/'+host+'/supplement/reuse.log')
        if args.check_build:
            for name,fingerprint in extra['products'].items():assert sha((root/name).read_bytes())==fingerprint,name
        for name,fingerprint in extra['libraries'].items():
            assert q['libraries'][name]['before']==fingerprint==q['libraries'][name]['after']
            if args.check_build:assert sha((root/name).read_bytes())==fingerprint,name
    aliases=read('command-hash-reconciliation.json')
    assert aliases['compiler_aliases_currently_identical'] and len(aliases['old_command_matches'])==1
    old_command=aliases['old_command_matches'][0]['command']
    old_prefix=aliases['old_command_matches'][0]['compiler']
    current_command=aliases['current_command'];current_prefix=current_command.split(' ',1)[0]
    assert old_command[len(old_prefix):]==current_command[len(current_prefix):]
    assert aliases['log_entries'][0][-1]!=aliases['log_entries'][-1][-1]
    feedback=q['tools_tests']['feedback']
    assert feedback['passed'] and feedback['scopes']==['tools'] and all(s['passed'] for s in feedback['stages'])
    logs=[name for name in q['members'] if name.startswith('tools-feedback/') and name.endswith('/python.log')]
    assert len(logs)==1
    text=archive.read(logs[0]).decode('utf-8')
    assert 'Ran 208 tests' in text and 'OK (skipped=4)' in text
    if 'retirement' in q:
        for name,fingerprint in q['retirement'].items():
            assert sha((here/name).read_bytes())==fingerprint
            receipt=json.loads((here/name).read_text(encoding='utf-8'))
            for item in receipt:
                assert item['removed']
                for source,value in item['files'].items():
                    assert value==q['members'][item['archive_prefix']+source],source
assert q['native_source_changes']==[] and q['original_outside_main_qualified']==11
assert q['frozen_visual_producer']['retired']
assert sha((here/'render.py').read_bytes().replace(b'\r\n',b'\n'))==q['frozen_visual_producer']['sha256']
for name,fingerprint in q['retirement_producers'].items():
    data=(here/name).read_bytes();assert sha(data)==fingerprint
    assert sha(lzma.decompress(data))==q['retirement_producer_raw'][name]
assert sha((here/'documentation-feedback.json').read_bytes())==q['documentation_feedback_sha256']
documentation=json.loads((here/'documentation-feedback.json').read_text(encoding='utf-8'))
assert documentation['passed'] and documentation['scopes']==['docs']
print('Verified: 9 sources/12 strict recipes; 843 old recipes preserved; 10/13 runtime passes per host, 3 red contracts retained; unchanged SDK; tools 208 tests/4 skips.')
