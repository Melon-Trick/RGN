"""Audit retained native results; no solver execution or timing verdict."""
import hashlib
import json
import zipfile
from pathlib import Path
root=Path(__file__).resolve().parent
receipt=json.loads((root/'receipt.json').read_text())
manifest=json.loads((root/'manifest.json').read_text())
def stable(value):
    if isinstance(value,dict):return {k:stable(v) for k,v in value.items() if not k.endswith(('_ms','_ns'))}
    if isinstance(value,list):return [stable(v) for v in value]
    return value
def functional(value):
    result=stable(value)
    for key in ('expansions','conflicts'):result['reservations']['catalog_result'].pop(key)
    return result
for name in ('evidence','producers'):
    assert hashlib.sha256((root/(name+'.zip')).read_bytes()).hexdigest()==receipt[name+'_zip_sha256']
with zipfile.ZipFile(root/'evidence.zip') as archive:
    assert set(archive.namelist())==set(manifest)
    for name,digest in manifest.items():assert hashlib.sha256(archive.read(name)).hexdigest()==digest,name
    comparisons=sorted(n for n in manifest if n.startswith('large/') and n.endswith('/comparison.json'))
    assert len(comparisons)==18
    bounded=exact=arrivals=0
    for name in comparisons:
        folder=name.removesuffix('/comparison.json')
        before=json.loads(archive.read(folder+'/reference/report.json'))
        after=json.loads(archive.read(folder+'/candidate/report.json'))
        mode=after['reservations']['cbs']['search_algorithm']
        assert before['reservations']['cbs']==after['reservations']['cbs']
        config=after['reservations']['cbs']
        assert (config['maximum_expansions'],config['maximum_nodes'],config['maximum_bytes'])==(1000000,4096,67108864)
        if mode=='bounded_arrival':
            assert functional(before)==functional(after) and after['navigation']=='succeeded'
            reached=sum(a['arrival_s'] is not None for a in after['agents'])
            assert reached==len(after['agents'])
            bounded+=1;arrivals+=reached
        else:
            assert mode=='exact' and after['navigation']==before['navigation']=='failed'
            assert all(d['reservations']['catalog_result']['expansions']==1000000 for d in [before,after])
            assert not any(a['arrival_s'] is not None for a in after['agents'])
            exact+=1
    assert (bounded,exact,arrivals)==(10,8,216)
    assert json.loads(archive.read('corpus-comparison.json'))['functional_equal']
    assert json.loads(archive.read('archive-identity.json'))['changed']==['navigation_cbs_reservations.cpp.obj']
    assert json.loads(archive.read('historical-benchmarks/navigation-engine-gate/regression.json'))['passed']
    for row in receipt['scopes']:assert row['passed'],row
print('Retained evidence verified: 36 native reports, 216 bounded arrivals, eight exact quota refusals.')
