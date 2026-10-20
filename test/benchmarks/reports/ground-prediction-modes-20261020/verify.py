"""Verify retained bytes, executed scopes, explicit policies and finite native observations."""
import hashlib
import json
from pathlib import Path
import sys
import tarfile
import xml.etree.ElementTree as ET


def verify(folder):
    proof=json.loads((folder/'qualification.json').read_text())
    archive=folder/proof['archive']['file']
    assert archive.stat().st_size==proof['archive']['bytes']
    assert hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive']['sha256']
    manifest={r['name']:r for r in proof['manifest']};assert len(manifest)==len(proof['manifest'])
    selected={};seen=set()
    with tarfile.open(archive,'r|gz') as tar:
        for member in tar:
            assert member.isfile() and member.name in manifest and member.name not in seen
            data=tar.extractfile(member).read();seen.add(member.name);expected=manifest[member.name]
            assert len(data)==expected['bytes'] and hashlib.sha256(data).hexdigest()==expected['sha256']
            if member.name.endswith(('.json','.xml','.log','.txt')):
                selected[member.name]=data
    assert seen==manifest.keys()
    def read(name):return json.loads(selected[name])
    for prefix,count in [('windows-final/',30),('linux/consumers/',28)]:
        receipts=[(name,read(name)) for name in selected if name.startswith(prefix) and name.endswith('/regression.json')]
        positive=[(name,q) for name,q in receipts if q['passed']]
        assert len(positive)==1
        name,q=positive[0];assert q['tests']==count
        assert next(s for s in q['stages'] if s['name']=='java')['passed']
        xml=ET.fromstring(selected[name.rsplit('/',1)[0]+'/tests.xml'])
        cases=xml.findall('.//testcase');assert len(cases)==count
        assert {c.get('name') for c in cases}==set(q['selected_tests'])
        assert all(c.find(tag) is None for c in cases for tag in ['failure','error','skipped'])
    for name in ['sdk-replays','studio-modes','final-checks','review']:
        assert read(name+'/qualification.json')['passed']
    assert read('recipes/javadoc-publication.json')['exit']==0
    assert all(r['noncomment_text_identical'] for r in read('recipes/javadoc-identity.json'))
    review=read('review/qualification.json');assert len(review['rows'])==5 and all(r['exit']==0 for r in review['rows'])
    assert read('sdk-replays/qualification.json')['totals']=={'0':47,'1':50}
    portable=[read(n) for n in selected if n.startswith('portable-replay/') and n.endswith('/qualification.json')]
    assert len(portable)==1 and portable[0]['passed'] and portable[0]['totals']=={'0':47,'1':50}
    identity=read('recipes/portable-identity.json');assert len(identity)==8
    for row in identity:
        assert row['identical'] and hashlib.sha256(selected[row['result']]).hexdigest()==row['portable_sha256']
    for mode,expected in [(0,47),(1,50)]:
        records=[]
        for case in read('inputs/cases.json'):
            actual=read('sdk-replays/'+case['name']+'-'+str(mode)+'.json')['results']
            if mode==0:
                reference=read('inputs/'+case['reference'])['results']
                assert len(reference)==len(actual)
                for before,after in zip(reference,actual):
                    physical=lambda row:json.dumps({k:v for k,v in row.items() if k!='work'},sort_keys=True)
                    assert physical(before)==physical(after)
                    assert before['work'].keys()==after['work'].keys()
                    assert all(after['work'][k]<=before['work'][k] for k in before['work'])
            records.extend(actual)
        complete=[r for r in records if r.get('schedule_status')==0]
        assert len(records)==50 and len(complete)==expected
        assert all(r['states'][-1]['velocity']==[0,0,0] and r['states'][-1]['acceleration']==[0,0,0] for r in complete)
    for row in read('sdk-replays/qualification.json')['rows']:
        if row['mode']==0:
            assert row['physical_status_retention_identical']
            assert all(v['after'][k]<=v['before'][k] for v in row['work'] for k in v['before'])
    recast=read('final-checks/qualification.json')['rows']
    assert recast[0]['navigation']=='succeeded' and recast[0]['steps']==1799
    assert recast[1]['navigation']=='incomplete' and recast[1]['steps']==1800
    assert b'ERROR SUMMARY: 0 errors' in selected['final-checks/abi-memcheck.log']
    assert proof['numeric_baseline']==164 and proof['goal_closed'] is False
    print('Retained qualification verified:',len(seen),'members; Windows 30/Linux 28; conditional 47/50 and 50/50.')


if __name__=='__main__':
    verify(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent)
