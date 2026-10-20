"""Verify retained bytes and finite claims; audit observed sphere-proxy chords exactly."""
from pathlib import Path
from fractions import Fraction
import hashlib,json,math,re,sys,tarfile
import numpy as np

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(1<<20),b''):h.update(block)
    return h.hexdigest()

def center(position,offset):
    return tuple(Fraction(float(np.float32(np.float32(a)+np.float32(b))))
                 for a,b in zip(position,offset))

def dot(a,b):return sum(x*y for x,y in zip(a,b))

def separated(a,b,c,radius):
    v=tuple(y-x for x,y in zip(a,b));w=tuple(y-x for x,y in zip(a,c))
    squared=dot(v,v);along=dot(w,v)
    if not squared or along<=0:return dot(w,w)>=radius*radius
    if along>=squared:
        w=tuple(y-x for x,y in zip(b,c));return dot(w,w)>=radius*radius
    return dot(w,w)*squared-along*along>=radius*radius*squared

def verify(folder):
    q=json.loads((folder/'qualification.json').read_text())
    archive=folder/q['archive']['file'];assert digest(archive)==q['archive']['sha256']
    assert archive.stat().st_size==q['archive']['bytes']
    wanted={r['name']:r for r in q['manifest']};assert len(wanted)==len(q['manifest'])
    selected={};seen=set()
    def keep(name):
        return (name.startswith(('inputs/','reference/native/'))
                or name in ['analysis/historical-contract-review.json','analysis/historical-review.json',
                            'analysis/identity-archive-windows.json','analysis/identity-archive-linux.json',
                            'evidence/sdk-benchmark-measurements/regression.json',
                            'evidence/identity-clang-review/qualification.json',
                            'evidence/strict-identity/qualification.json']
                or name.startswith('evidence/rolling-runtime/') and name.endswith('.json')
                or name.startswith('evidence/final-lattice-profile/')
                or name.endswith('/bounded-summary.json')
                or name.startswith('validation/') and name.endswith('/regression.json'))
    with tarfile.open(archive,'r|*') as tar:
        for member in tar:
            assert member.isfile() and member.name in wanted and member.name not in seen
            assert not Path(member.name).is_absolute() and '..' not in Path(member.name).parts
            seen.add(member.name);expected=wanted[member.name];h=hashlib.sha256();chunks=[]
            stream=tar.extractfile(member)
            for block in iter(lambda:stream.read(1<<20),b''):
                h.update(block)
                if keep(member.name):chunks.append(block)
            assert h.hexdigest()==expected['sha256'] and member.size==expected['bytes'],member.name
            if keep(member.name):selected[member.name]=b''.join(chunks)
    assert seen==wanted.keys()
    read=lambda name:json.loads(selected[name])
    total_before=total_after=chords=pairs=0
    for name in ['forward','reverse','mixed','retired']:
        before=read('reference/native/'+name+'.json')['results']
        after=read('evidence/rolling-runtime/'+name+'.json')['results']
        capture=read('inputs/'+name+'/capture.json')
        assert [r['actor'] for r in before]==[r['actor'] for r in after]
        old={r['actor'] for r in before if r['schedule_status']==0}
        new={r['actor'] for r in after if r['schedule_status']==0}
        assert old<=new;total_before+=len(old);total_after+=len(new)
        fixed=[a for a in capture['actors'] if a['enabled'] and (a['parked'] or a['arrived'])]
        for a,b in zip(before,after):
            assert a['route_points']==b['route_points'] and a['mover_before']==b['mover_before']
            mover=b['mover_before'];points=[center(s['position'],mover['center_offset']) for s in b['states']]
            bodies=[(center(o['position'],o['center_offset']),Fraction(mover['radius'])+Fraction(o['radius'])) for o in fixed]
            for first,second in zip(points,points[1:]):
                chords+=1
                for obstacle,radius in bodies:
                    assert separated(first,second,obstacle,radius),(name,b['actor'],'physical overlap')
                    pairs+=1
            if b['schedule_status']==0:
                state=b['states'][-1];assert state['velocity']==state['acceleration']==[0,0,0]
                region=mover['arrival_subset']
                assert math.dist(state['position'],region['position'])<=region['tolerance']
    assert (total_before,total_after)==(43,47)
    for role,value in [('reference',105626154),('candidate',46570937)]:
        raw=selected['evidence/final-lattice-profile/'+role+'.callgrind'].decode()
        assert int(re.search(r'^totals: (\d+)',raw,re.M)[1])==value
    assert selected['evidence/final-lattice-profile/reference.stdout']==selected['evidence/final-lattice-profile/candidate.stdout']
    review=read('analysis/historical-contract-review.json')
    assert review['passed'] and len(review['rows'])==149 and not review['failures']
    assert len(read('analysis/historical-review.json')['failures'])==24
    for platform in ['windows','linux']:
        data=read('analysis/identity-archive-'+platform+'.json')
        assert data['same_member_names'] and data['changed_members']==['navigation_cbs_reservations.cpp.'+('obj' if platform=='windows' else 'o')]
        bounded=read('evidence/identity-replays-'+platform+'/bounded-summary.json')
        assert bounded['passed'] and bounded['arrivals']=={'reference':192,'candidate':192}
    for role,count in [('windows-final56',56),('linux-final56',56),('linux-initial95',95)]:
        report=read('validation/'+role+'/regression.json')
        assert report['passed'] and len(report['selected_tests'])==count
        assert any(s['name']=='java' and s['passed'] for s in report['stages']) and report['publication']
    assert read('evidence/sdk-benchmark-measurements/regression.json')['passed']
    assert read('evidence/identity-clang-review/qualification.json')['same_inherited_errors']
    assert read('evidence/strict-identity/qualification.json')['exit']==0
    print(json.dumps({'members':len(seen),'isolated_completions':total_after,
                      'observed_chords_exactly_audited':chords,'sphere_pairs_exactly_audited':pairs,
                      'historical_reports_reviewed':149,'final_tests_per_platform':56},indent=2))

if __name__=='__main__':verify(Path(__file__).resolve().parent)
