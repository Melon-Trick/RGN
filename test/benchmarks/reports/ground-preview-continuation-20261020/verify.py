"""Verify retained diagnostic bytes and explicitly rejected alternatives, not feature closure."""
from pathlib import Path
import hashlib,json,struct,tarfile

def verify(folder):
    q=json.loads((folder/'qualification.json').read_text(encoding='utf-8-sig'))
    archive=folder/q['archive']['file']
    assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive']['sha256']
    wanted={r['name']:r for r in q['manifest']};seen=set();selected={}
    with tarfile.open(archive,'r|*') as tar:
        for member in tar:
            assert member.isfile() and member.name in wanted and member.name not in seen
            assert not Path(member.name).is_absolute() and '..' not in Path(member.name).parts
            data=tar.extractfile(member).read();expected=wanted[member.name];seen.add(member.name)
            assert len(data)==expected['bytes'] and hashlib.sha256(data).hexdigest()==expected['sha256']
            if member.name.endswith('.json'):selected[member.name]=json.loads(data)
    assert seen==wanted.keys()
    read=lambda name:selected[name]
    base=read('comparison/qualification.json');assert len(base['rows'])==1
    assert base['rows'][0]['completed_total']==47 and base['rows'][0]['recast']['navigation']=='succeeded'
    timeout=read('timeout-observation.json')
    assert timeout['timeout_seconds']==240 and not timeout['native_report_produced'] and not timeout['all_recovery_variant_executed']
    original=read('comparison/baseline/forward.json')['results']
    bits=lambda v:tuple(struct.pack('f',x) for x in v)
    summaries=[]
    for actor,total,start,step,same in [(4,64,124,195,6),(10,122,24,164,7),(38,135,72,220,9)]:
        native=read(f'policy-trace/{actor}.json')['results'][0]
        before=next(r for r in original if r['actor']==actor)
        assert native['states']==before['states'] and native['schedule_steps']==step and native['schedule_status']==before['schedule_status']
        keys={bits(s['position']+s['velocity']+s['acceleration']):i for i,s in enumerate(native['states'])}
        anticipations=[];future=None
        for event in read(f'policy-trace/{actor}-events.json'):
            if event['event']=='future-refusal':future=event
            elif event['event']=='selected-anticipation':
                assert future and bits(event['position']+event['velocity']+event['acceleration'])==bits(future['position']+future['velocity']+future['acceleration'])
                anticipations.append((keys[bits(event['position']+event['velocity']+event['acceleration'])],future['future_step'],bits(event['command_velocity'])==bits(future['command_velocity'])))
        assert len(anticipations)==total and anticipations[0][:2]==(start,31)
        assert sum(x[2] for x in anticipations)==same
        summaries.append({'actor':actor,'anticipations':total,'first_step':start})
    curve=read('curvature-coupled/qualification.json')['rows'][0]
    assert curve['completed_total']==49 and curve['recast']['navigation']=='incomplete'
    assert next(r for r in curve['cases'] if r['case']=='mixed')['lost']==[14]
    assert next(r for r in curve['cases'] if r['case']=='forward')['gained']==[4,10,38]
    matched=read('matched-alternative/qualification.json')['rows'][0]
    assert matched['completed_total']==47 and matched['recast']['navigation']=='succeeded'
    assert not any(r['gained'] or r['lost'] for r in matched['cases'])
    assert [(r['actor'],r['steps']) for r in matched['cases'][0]['failures']]==[(4,194),(10,163),(38,219)]
    print(json.dumps({'verified_members':len(seen),'traces':summaries,'prototypes_integrated':0},indent=2))

if __name__=='__main__':verify(Path(__file__).resolve().parent)
