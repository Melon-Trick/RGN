"""Audit native evidence and the offline witness; does not certify a native portfolio implementation."""
from pathlib import Path
from fractions import Fraction
import hashlib,importlib.util,json,math,tarfile

def verify(folder):
    q=json.loads((folder/'qualification.json').read_text())
    wanted={r['name']:r for r in q['manifest']};seen=set();selected={}
    archive=folder/q['archive']['file'];h=hashlib.sha256()
    with archive.open('rb') as stream:
        for block in iter(lambda:stream.read(1<<20),b''):h.update(block)
    assert h.hexdigest()==q['archive']['sha256'] and archive.stat().st_size==q['archive']['bytes']
    def keep(name):
        return name.startswith(('reference/','inputs/','finite-braking-prefix/finite-braking-prefix/')) and name.endswith('.json') or name.endswith('/qualification.json') or name in ['campaign-summary.json','preparation-witness.json']
    with tarfile.open(archive,'r|*') as tar:
        for member in tar:
            assert member.isfile() and member.name in wanted and member.name not in seen
            assert not Path(member.name).is_absolute() and '..' not in Path(member.name).parts
            expected=wanted[member.name];digest=hashlib.sha256();chunks=[]
            stream=tar.extractfile(member)
            for block in iter(lambda:stream.read(1<<20),b''):
                digest.update(block)
                if keep(member.name):chunks.append(block)
            assert digest.hexdigest()==expected['sha256'] and member.size==expected['bytes'],member.name
            seen.add(member.name)
            if keep(member.name):selected[member.name]=json.loads(b''.join(chunks))
    assert seen==wanted.keys()
    read=lambda name:selected[name]
    matrix=read('campaign-summary.json');assert len(matrix['variants'])==23 and matrix['native_isolated_executions']==1150 and not matrix['new_production_code']
    assert json.loads((folder/'campaign-summary.json').read_text())==matrix
    for variant in matrix['variants']:
        report=read(variant['report']);assert report['completed'] and report['sdk']['sha256']=='b7b7498550bbd05612d98f698e20051ffeaaaef0cf4b5e749f5027891583047c'
        row=next(r for r in report['rows'] if r['variant']==variant['variant'])
        assert sum(len(c['completed']) for c in row['cases'])==variant['completions']
        assert sum(len(c['completed'])+len(c['failures']) for c in row['cases'])==50
        assert row['recast']==variant['recast']
    witness=read('preparation-witness.json');assert json.loads((folder/'preparation-witness.json').read_text())==witness
    spec=importlib.util.spec_from_file_location('exact_motion_audit',folder.parent/'ground-prediction-gate-20261020/verify.py')
    audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
    chosen_rows=[];chords=pairs=0
    for name in ['forward','reverse','mixed','retired']:
        reference=read('reference/'+name+'.json')['results']
        alternative=read('finite-braking-prefix/finite-braking-prefix/'+name+'.json')['results']
        capture=read('inputs/'+name+'/capture.json');scene=read('inputs/'+name+'/scene.json')
        fixed=[a for a in capture['actors'] if a['enabled'] and(a['parked'] or a['arrived'])]
        assert [r['actor'] for r in reference]==[r['actor'] for r in alternative]
        for before,second in zip(reference,alternative):
            assert before['mover_before']==second['mover_before'] and before['route_points']==second['route_points']
            mode='tracking';chosen=before;debit=before['schedule_steps'];quota=before['schedule_maximum_steps']
            if before['schedule_status']!=0:
                assert before['schedule_status']==2 and debit<quota
                mode='braking_prefix';chosen=second;debit+=second['schedule_steps']
            assert chosen['schedule_status']==0 and debit<=quota
            mover=chosen['mover_before'];states=chosen['states'];assert states[-1]['velocity']==states[-1]['acceleration']==[0,0,0]
            assert math.dist(states[-1]['position'],mover['arrival_subset']['position'])<=mover['arrival_subset']['tolerance']
            centers=[audit.center(s['position'],mover['center_offset']) for s in states]
            bodies=[(audit.center(o['position'],o['center_offset']),Fraction(mover['radius'])+Fraction(o['radius'])) for o in fixed]
            for first,last in zip(centers,centers[1:]):
                chords+=1
                for point,radius in bodies:
                    assert audit.separated(first,last,point,radius),(name,chosen['actor'])
                    pairs+=1
            chosen_rows.append({'case':name,'actor':chosen['actor'],'selected_mode':mode,'first_trial_steps':before['schedule_steps'],'selected_execution_steps':chosen['schedule_steps'],'preparation_physical_steps':debit,'configured_schedule_steps':quota,'configured_prediction_steps':scene['actors'][chosen['actor']]['controller']['maximumPredictionSteps']})
    assert chosen_rows==witness['rows'] and len(chosen_rows)==50
    assert (chords,pairs)==(17145,842170)
    recast=read('reference/recast.json');assert recast['navigation']=='succeeded' and recast['steps']==1799
    print(json.dumps({'members':len(seen),'native_variants':23,'isolated_native_executions':1150,'offline_selected_completions':50,'exact_chords':chords,'exact_sphere_pairs':pairs,'native_selector_integrated':False},indent=2))

if __name__=='__main__':verify(Path(__file__).resolve().parent)
