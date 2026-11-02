"""Verify the retained cohort extraction evidence; no build or checkout scan."""
from pathlib import Path
import hashlib, json, lzma, re, sys, tarfile

def sha(raw): return hashlib.sha256(raw).hexdigest()
def main():
    report=Path(__file__).resolve().parent
    recording=len(sys.argv)==3 and sys.argv[1]=='--record'
    if recording:
        owner=Path(sys.argv[2]);files={p.relative_to(owner).as_posix():p.read_bytes() for p in owner.rglob('*') if p.is_file()}
    else:
        index=json.loads((report/'archive.json').read_text(encoding='utf-8'));archive=report/index['archive']
        assert archive.stat().st_size==index['bytes'] and sha(archive.read_bytes())==index['sha256']
        files={}
        with tarfile.open(archive,'r:xz') as stream:
            for name,entry in index['files'].items():
                raw=stream.extractfile(entry['member']).read();assert len(raw)==entry['bytes'] and sha(raw)==entry['sha256'],name;files[name]=raw
    def raw(name): return files[name] if name in files else lzma.decompress(files[name+'.xz'])
    def data(name): return json.loads(raw(name))
    def outputs(phase,platform):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',raw(f'{phase}-{platform}/native.log').decode().replace('\r\n','\n'),re.S))
    def functional(value):
        if isinstance(value,dict) and isinstance(value.get('metrics'),dict):
            for key in ('initial_query_milliseconds','wall_clock_milliseconds'):
                if key in value['metrics']: value['metrics'][key]='<measured CPU value>'
        return value
    def records(values,prefix):
        return [{k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)} for value in values.values() for line in value.splitlines() if line.startswith(prefix)]
    plan=data('plan.json');assert len(plan['paths'])==8 and not plan['wiring'];assert plan['report']=='test/benchmarks/reports/'+report.name
    shared={f'rgn.lab-shared-scene-{i}' for i in range(5)}
    expected=shared|{'rgn.lab-agent-body','rgn.lab-physics-branch','rgn.lab-update-observation','rgn.lab-physics-admission','rgn.lab-ground-physics'}
    fixtures={'test/lab/tests/support/shared_scene/capture.h','test/lab/tests/shared_scene_tests.cpp'}
    result={}
    for platform in ('windows','linux'):
        before=outputs('baseline',platform);after=outputs('final',platform);focused=outputs('focused',platform)
        assert set(before)==set(after)==expected and set(focused)==shared
        after.update(focused)
        for phase,count in [('baseline',10),('corrected',10),('final',10),('focused',5)]:
            prefix=f'{phase}-{platform}/';assert data(prefix+'command.json')['returncode']==0
            assert raw(prefix+'native.log').decode().count('Test Passed.')==count
            reports=[n for n in files if n.startswith(prefix+'development/') and n.endswith('/regression.json')];assert len(reports)==1
            regression=data(reports[0]);assert regression['passed'] and len(regression['selected_tests'])==count and all(s['passed'] for s in regression['stages'])
            if phase=='focused':assert regression['scopes']==['lab-shared-scene']
        inputs=data(f'focused-{platform}/inputs.json');assert set(inputs)==set(plan['paths'])
        for name,digest in inputs.items():assert sha(raw(f'focused-{platform}/source/'+name).replace(b'\r\n',b'\n'))==digest,name
        full=data(f'final-{platform}/inputs.json')
        for name in set(inputs)-fixtures:assert inputs[name]==full[name],name
        def build_log(phase):
            names=[n.removesuffix('.xz') for n in files if n.startswith(f'{phase}-{platform}/development/') and n.removesuffix('.xz').endswith('/build.log')]
            assert len(names)==1
            return raw(names[0]).decode()
        assert 'jolt.cpp' in build_log('candidate')
        assert 'shared_scene_tests.cpp' in build_log('corrected')
        assert 'shared_scene_tests.cpp' in build_log('focused')
        candidate=data(f'candidate-{platform}/inputs.json')
        for name in inputs:
            if name not in fixtures and not name.endswith(('jolt_cohort_branch.h','jolt_cohort_dynamics.h')):assert candidate[name]==inputs[name],name
        baseline=data(f'baseline-{platform}/inputs.json');assert len(baseline)==6
        for name,digest in baseline.items():assert sha(raw(f'baseline-{platform}/source/'+name).replace(b'\r\n',b'\n'))==digest
        cases=records(after,'native_cohort_branch ');assert len(cases)==30
        assert {r['category'] for r in cases}==set(range(5)) and {r['variant'] for r in cases}=={0,4,8,12,16,20}
        for r in cases:
            assert r['agents']==1 and r['released']==1 and r['source_updates']==(1 if r['category']==0 else 0)
            assert r['work']==[7,9,4,6,7][r['category']]
        jsonlines=0
        for name in expected:
            a=before[name].splitlines();b=[v for v in after[name].splitlines() if not v.startswith('native_cohort_branch ')];assert len(a)==len(b),name
            for x,y in zip(a,b):
                if x.startswith('{'):assert functional(json.loads(x))==functional(json.loads(y)),name;jsonlines+=1
                else:assert x==y,(name,x,y)
        assert jsonlines==19 and sum(len(v.splitlines()) for v in before.values())==24302
        manifests=[data(f'{phase}-{platform}/component-artifacts.json') for phase in ('baseline','final')]
        tables=[{r['path']:r for r in m} for m in manifests];assert set(tables[0])==set(tables[1]) and len(tables[0])==161
        counts={'.csv':0,'.json':0,'.ndjson':0}
        for name in tables[0]:
            values=[]
            for phase,table in zip(('baseline','final'),tables):
                r=table[name];value=raw(f'{phase}-{platform}/'+r['retained']);value=lzma.decompress(value) if r['retained'].endswith('.xz') else value
                assert len(value)==r['bytes'] and sha(value)==r['sha256'];values.append(value)
            suffix=Path(name).suffix;counts[suffix]+=1
            if suffix=='.csv':assert values[0]==values[1],name
            elif suffix=='.json':assert functional(json.loads(values[0]))==functional(json.loads(values[1])),name
            else:assert [functional(json.loads(v)) for v in values[0].splitlines()]==[functional(json.loads(v)) for v in values[1].splitlines()],name
        assert counts=={'.csv':12,'.json':92,'.ndjson':57}
        ground=[]
        for value in after.values():
            ground += [{k:float(v) if k in ('speed','goal_error') else int(v) for k,v in re.findall(r'(\w+)=([^ ]+)',line)} for line in value.splitlines() if line.startswith('service_dynamic_journey ')]
        ground=[r for r in ground if r['category']>=5 and r['finish']==0]
        assert len(ground)==30 and sum(r['members'] for r in ground)==60 and max(r['work'] for r in ground)==1276 and all(r['speed']==0 for r in ground)
        old=raw(f'baseline-{platform}/source/test/lab/tests/support/shared_scene/capture.h');new=raw(f'focused-{platform}/source/test/lab/tests/support/shared_scene/capture.h')
        assert b'PhysicsBranchWork& work_;' in old and b'PhysicsBranchWork& work_;' not in new
        assert b'bool listening_' in old and b'bool listening_' not in new
        assert b'std::array<CapturedFrame, ticks / 2> expected_;' in new
        assert b'captureOwned<CapturedScene>' in new
        native=raw(f'focused-{platform}/source/test/lab/src/physics/jolt_cohort_branch.h')
        assert b'expected_' not in native and b'test::' not in native and b'16384' not in native
        result[platform]=dict(inputs=inputs,old_lines=24302,new_cases=cases,artifacts=counts,stdout={k:sha(v.encode()) for k,v in after.items()},ground_arrivals=len(ground),ground_bodies=60,ground_max_work=1276)
    assert result['windows']['inputs']==result['linux']['inputs'] and result['windows']['new_cases']==result['linux']['new_cases']
    reviews=data('review-qualified.json');formats=data('format.json');assert len(reviews)==16 and len(formats)==8
    assert {(r['source'],r['mode']) for r in reviews}=={(n,m) for n in plan['paths'] for m in ('strict','cognitive')}
    for r in reviews:
        assert r['returncode']==0 and r['lf_sha256']==result['windows']['inputs'][r['source']]
        assert any({**v,'phase':r['phase']}==r for v in data(r['phase']+'/results.json'))
        assert any(v['source']==r['source'] and v['lf_sha256']==r['lf_sha256'] and v['passed'] for v in formats)
    assert data('render-linux.json')['returncode']==0
    if recording:(owner/'qualification.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    else:
        assert result==data('qualification.json')
        storage=json.loads((report/'storage.json').read_text(encoding='utf-8'))
        assert storage['windows_retired'] and not storage['overrun'] and not storage['linux']['present']
    print(json.dumps({k:{name:value for name,value in r.items() if name not in ('inputs','stdout','new_cases')} for k,r in result.items()},indent=2))
if __name__=='__main__':main()
