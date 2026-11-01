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
            if name in ['qualification.json','review-qualified.json','review-inherited.json','format.json','extraction.json']:
                saved[name]=json.loads(raw)
summary=saved['qualification.json'];assert set(summary)=={'windows','linux'}
for result in summary.values():
    assert result['ctests']==5 and result['variants']==30 and result['categories']==5
    assert result['model_comparisons']==6 and result['invalid_inputs']==6
    assert len(result['historical'])==5 and all(r['identical'] for r in result['historical'])
    assert result['old_lines']==111==sum(r['lines'] for r in result['historical'])
reviews=saved['review-qualified.json'];assert len(reviews)==10
assert sum(r['returncode']==0 for r in reviews)==9
inherited=[r for r in reviews if r['returncode']!=0]
assert len(inherited)==1 and inherited[0]['source'].endswith('/tests/engine_driven_tests.cpp')
assert inherited[0]['mode']=='cognitive' and inherited[0]['inherited_unchanged']=='review-inherited.json'
debt=saved['review-inherited.json']
assert debt['body_unchanged'] and debt['complexity']==55 and debt['threshold']==25
formats=saved['format.json'];assert len(formats)==5 and all(r['passed'] for r in formats)
for r in reviews:
    assert r['lf_sha256']==summary['windows']['inputs'][r['source']]==summary['linux']['inputs'][r['source']]
    assert any(f['source']==r['source'] and f['lf_sha256']==r['lf_sha256'] for f in formats)
proof=saved['extraction.json']
assert all(proof[k] for k in ['existing_entry_guards_unchanged','existing_action_movement_stage_tail_unchanged','public_declarations_layout_unchanged','test_wiring_limited_to_private_include'])
print('Verified 5 CTests/OS;30 variants/5 categories,6 model comparisons,6 null refusals;111 historical lines exact/OS;9 passing reviews, inherited55 unchanged.')
