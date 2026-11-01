from pathlib import Path
import hashlib
import json
import tarfile

report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());path=report/index['archive']
assert path.stat().st_size==index['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest()==index['sha256']
members={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
saved={}
with tarfile.open(path,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name in ['qualification.json','review-qualified.json','format.json','wiring.json']:
                saved[name]=json.loads(raw)
summary=saved['qualification.json'];assert set(summary)=={'windows','linux'}
for result in summary.values():
    assert result['ctests']==3 and result['round_trips']==3 and result['refusals']==2
    cases=result['cases'];assert len(cases)==5 and sum(int(c[5]) for c in cases)==3
    assert sum(c[0]!='0' for c in cases)==2
    for c in cases:
        assert int(c[6])>0 and int(c[6])<=int(c[7]) and int(c[8])>0
        if c[5]=='1':assert c[6]==c[7] and c[9]=='0'
        else:assert int(c[6])<int(c[7]) and c[9]!='0'
    assert len(result['historical'])==3 and all(r['identical'] for r in result['historical'])
    assert len(result['csvs'])==2 and all(r['identical'] for r in result['csvs'])
reviews=saved['review-qualified.json'];assert len(reviews)==12 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==6 and all(r['passed'] for r in formats)
for r in reviews:
    assert r['lf_sha256']==summary['windows']['inputs'][r['source']]==summary['linux']['inputs'][r['source']]
    assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
assert saved['wiring.json']['old_terminal_status_identities_unchanged']
assert saved['wiring.json']['tracking_gate'] and saved['wiring.json']['arrival_gate'] and saved['wiring.json']['stopping_gate']
print('Verified 3 CTests/OS; 3 physical reserved round trips and 2 moving-body refusals/OS; historical outputs/2 CSVs exact; 12 reviews.')
