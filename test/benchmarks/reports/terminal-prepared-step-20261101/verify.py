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
            if name in ['qualification.json','review-qualified.json','format.json','extraction.json','interruption-audit.json','recovery-input-invalidation.json']:
                saved[name]=json.loads(raw)
summary=saved['qualification.json'];assert set(summary)=={'windows','linux'}
for result in summary.values():
    assert result['ctests']==3 and result['sequences']==6 and result['frames']==432 and result['categories']==5
    cases=result['cases'];assert len(cases)==len({tuple(c[:4]) for c in cases})==36
    assert sum(int(c[4]) for c in cases)==432 and sum(c[2]=='0' for c in cases)==6
    assert all(int(c[4])==(72 if c[2]=='0' else 0) and int(c[5])>0 for c in cases)
    assert len(result['historical'])==3 and all(r['identical'] for r in result['historical'])
    assert len(result['csvs'])==2 and all(r['identical'] for r in result['csvs'])
reviews=saved['review-qualified.json'];assert len(reviews)==6 and all(r['returncode']==0 for r in reviews)
formats=saved['format.json'];assert len(formats)==3 and all(r['passed'] for r in formats)
for r in reviews:
    assert r['lf_sha256']==summary['windows']['inputs'][r['source']]==summary['linux']['inputs'][r['source']]
    assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
proof=saved['extraction.json']
assert all(proof[k] for k in ['actual_application_body_unchanged','retained_executor_fields_unchanged','existing_status_identities_unchanged','wrapper_composes_same_owner'])
assert proof['sequence_at_call_sites_unchanged']==2
assert all(r['matches'] for r in saved['interruption-audit.json']['source_integrity'])
assert saved['interruption-audit.json']['incomplete_or_invalid_results_are_not_passes']
assert saved['recovery-input-invalidation.json']['source']=='test/lab/tests/physics_branch_tests.cpp'
print('Verified3 CTests/OS;36 cases/5 categories,6 complete sequences/432 real frames per OS;old outputs/2 CSVs exact;6 reviews.')
