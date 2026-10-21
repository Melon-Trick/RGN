"""Verify retained evidence; --current also checks present sources and configured binaries."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile

def digest(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current',action='store_true')
    args=parser.parse_args()
    base=Path(__file__).resolve().parent; root=base.parents[3]
    proof=json.loads((base/'qualification.json').read_text())
    assert proof['passed'] and proof['native_continuation_integrated']
    assert not proof['remaining_closed'] and not proof['generic_scheduler_qualified']
    assert digest((base/'evidence.zip').read_bytes())==proof['archive_sha256']
    assert digest((base/'studio-reserved-execution.png').read_bytes())==proof['visual_sha256']
    with zipfile.ZipFile(base/'evidence.zip') as archive:
        def read(name): return json.loads(archive.read(name))
        assert set(archive.namelist())==set(proof['entries'])
        assert not any('docs/edgn/steering.txt' in name for name in archive.namelist())
        for name,sha in proof['entries'].items(): assert digest(archive.read(name))==sha,name
        for name in ['README.md','verify.py']:
            assert archive.read('report/'+name)==(base/name).read_bytes()
        for name,sha in proof['source_files'].items():
            assert digest(archive.read('frozen/'+name).replace(b'\r\n',b'\n'))==sha,name
            if args.current: assert digest((root/name).read_bytes().replace(b'\r\n',b'\n'))==sha,name
        required={'rgn.editor-actor-continuation','rgn.editor-reserved-execution','rgn.editor-actor-frame',
                  'rgn.editor-action-continuation','rgn.editor-reservation-corpus',
                  'rgn.ground-motion-corpus','rgn.movement-continuation','rgn.c-api-movement-continuation'}
        for platform in ['windows','linux']:
            prefix='validation/'+platform+'/'
            result=read(prefix+'regression.json')
            tests=ET.fromstring(archive.read(prefix+'tests.xml'))
            assert tests.get('tests')=='35'
            cases={t.get('name'):t for t in tests.findall('testcase')}
            if platform=='windows':
                assert not result['passed']
                assert {name for name,t in cases.items() if t.find('failure') is not None}=={'rgn.editor-boundaries'}
                assert all(s['passed'] for s in result['stages'] if s['name']!='tests')
                prefix='validation/windows-final/'
                final=read(prefix+'regression.json')
                assert final['passed'] and final['tests']==9 and all(s['passed'] for s in final['stages'])
                final_tests=ET.fromstring(archive.read(prefix+'tests.xml'))
                assert all(int(final_tests.get(k,0))==0 for k in ['failures','errors','skipped','disabled'])
                overlay={t.get('name'):t for t in final_tests.findall('testcase')}
                assert set(overlay)<=set(cases) and 'rgn.editor-boundaries' in overlay
                cases.update(overlay)
            else:
                assert result['passed'] and result['tests']==35
                assert all(s['passed'] for s in result['stages'])
                assert all(int(tests.get(k,0))==0 for k in ['failures','errors','skipped','disabled'])
            assert all(t.find('failure') is None and t.get('status')=='run' for t in cases.values())
            names=set(cases)
            assert names==set(result['selected_tests']) and required<=names
            output='\n'.join(t.findtext('system-out') or '' for t in cases.values())
            assert 'actor_continuation_playbacks=12' in output and 'reserved_runner_replays=6' in output
            assert 'reserved_runner_refusal_categories=4 body_pose_variants=12' in output
            java=archive.read(prefix+'java.log')
            assert b'RGN Java binding test suite passed' in java and b'BUILD SUCCESSFUL' in java
            assert b':verifyPublication' in java
            for name in [*(f'execution-{i}' for i in range(6)),'volume-idle']:
                data=read('runtime/'+platform+'/'+name+'.json'); execution=data['reserved_execution']
                assert data['verdict']=='unverified' and not data['error']
                assert execution['active'] and execution['enabled'] and execution['ledger_enabled']
                assert execution['authorized_frames']==execution['applied_frames']==data['steps']
                assert execution['next_seconds']==data['simulation_s']
                assert execution['admitted_bytes']<=execution['maximum_workspace_bytes']
                assert all(not a['first_failure'] and not a['body_failed'] for a in data['agents'])
                if name!='volume-idle': assert data['navigation']=='succeeded'
        red=read('red/qualification.json')
        assert red['passed'] and red['reference_commit']=='9bde7428'
        assert red['transport_adaptation']=='actionState -> proposedMotion'
        assert [s['exit'] for s in red['stages']]==[0,0,1]
        assert b'published observations are native next, not Euler reconstruction' in archive.read('red/red.log')
        review=read('review/qualification.json')
        assert review['passed'] and len(review['sources'])==10 and len(review['stages'])==30
        assert all(s['exit']==0 for s in review['stages'])
        for name,sha in review['sources'].items(): assert digest(archive.read('frozen/'+name))==sha,name
        formatting=read('format.json'); assert formatting['passed'] and len(formatting['sources'])==35
        for name,sha in formatting['sources'].items():
            assert digest(archive.read('frozen/'+name).replace(b'\r\n',b'\n'))==sha,name
        assert read('boundaries.json')['passed']
        sanitizer=read('sanitizer/qualification.json')
        assert sanitizer['passed'] and len(sanitizer['stages'])==7
        assert all(s['exit']==0 for s in sanitizer['stages'])
        for name,sha in sanitizer['sources'].items(): assert digest(archive.read('frozen/'+name))==sha,name
        memory=read('memcheck/qualification.json')
        assert memory['passed'] and memory['tool_version']=='valgrind-3.27.1'
        for name,sha in memory['binaries'].items():
            log=archive.read('memcheck/'+name+'.log')
            assert b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed -- no leaks are possible' in log
            if args.current: assert digest((root/'build/Linux/editor-headless/tools/editor'/name).read_bytes())==sha
        benchmarks=read('benchmarks/final/qualification.json')
        assert benchmarks['passed'] and len(benchmarks['rows'])==21
        assert benchmarks['native_archive_sha256']==memory['native_archive_sha256']
        prior=read('benchmarks/original/regression.json')
        assert prior['passed'] and len(prior['rows'])==21 and not prior['failures']
        for row in benchmarks['rows']:
            original=next(r for r in prior['rows'] if r['name']==row['name'])
            assert row['sha256']==original['linked']['reference']['sha256']==original['linked']['candidate']['sha256']
            assert row['inherited_original_absolute_contract']
        profile=read('profile/qualification.json')
        assert profile['passed'] and profile['samples']>0 and not profile['lost_events']
        assert profile['unknown_percent']==0 and len(profile['non_cpu_facts_identical'])>=7
        assert profile['binary_sha256']==memory['binaries']['rgn.editor-reserved-execution-tests']
        historical=read('historical/qualification.json')
        assert historical['passed'] and len(historical['rows'])==2
        assert all(r['non_cpu_facts_identical'] for r in historical['rows'])
        for name in ['execution-2','execution-3','volume-idle']:
            assert read('visual-inputs/'+name+'.json')==read('runtime/linux/'+name+'.json')
        assert not read('rejected/windows/regression.json')['passed']
        assert not read('rejected/review/qualification.json')['passed']
        for platform,build in [('windows','Windows/editor'),('linux','Linux/editor-headless')]:
            sha=proof['native_archives'][platform]
            if args.current: assert digest((root/'build'/build/'native/librgn_native.a').read_bytes())==sha
        assert proof['native_archives']['linux']==memory['native_archive_sha256']
    print('Studio reserved execution: retained evidence verified; scheduling and nine Ground refusals remain open.')

if __name__=='__main__': main()
