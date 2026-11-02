"""Verify retained terminal-publication evidence without extracting or rerunning tests."""
from pathlib import Path
import csv,hashlib,io,json,lzma,re,tarfile

p=Path(__file__).resolve().parent;i=json.loads((p/'archive.json').read_text())
sha=lambda raw:hashlib.sha256(raw).hexdigest()
a=p/i['archive'];assert a.stat().st_size==i['bytes'] and sha(a.read_bytes())==i['sha256']
members={};saved={};seen=set()
for name,row in i['files'].items():members.setdefault(row['member'],[]).append((name,row))
with tarfile.open(a,'r:xz') as stream:
    for member in stream:
        assert member.isfile() and member.name in members
        raw=stream.extractfile(member).read()
        for name,row in members[member.name]:
            assert len(raw)==row['bytes'] and sha(raw)==row['sha256'];seen.add(name)
            if (name in ['qualification.json','review-qualified.json','format.json','render.json','terminal.csv','retirement.csv']
                or name.startswith(('before-','red-','candidate-','focused-','final-','portable-')) and
                    (name.endswith(('native.log','native.log.xz','command.json')) or '/source/' in name)):
                saved[name]=raw
assert seen==set(i['files'])
q=json.loads(saved['qualification.json']);assert set(q)=={'windows','linux'}
def outputs(phase,platform):
    name=f'{phase}-{platform}/native.log'
    raw=saved[name] if name in saved else lzma.decompress(saved[name+'.xz'])
    text=raw.decode().replace('\r\n','\n').replace('\r','')
    return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',text,re.S))
for platform,r in q.items():
    assert (r['ctests'],r['completions'],r['allocation_refusals'],r['published'],r['abandoned'],r['released_after'])==(5,30,18,24,6,12)
    assert r['terminal_categories']==r['retirement_categories']==5
    for family in ['terminal','retirement']:
        rows=r[family+'_cases'];assert len(rows)==30 and len(set(tuple(c[:3]) for c in rows))==30
    assert sum(int(c[4]) for c in r['terminal_cases'])==18 and sum(int(c[5]) for c in r['terminal_cases'])==30
    assert sum(int(c[3]) for c in r['retirement_cases'])==24 and sum(int(c[4]) for c in r['retirement_cases'])==12
    for phase,code in [('before',0),('red',1),('candidate',1),('focused',0),('red-final',1),('final',0),('portable',0)]:
        assert json.loads(saved[f'{phase}-{platform}/command.json'])['returncode']==code
    before=outputs('before',platform);final=outputs('final',platform)
    assert len(before)==len(final)==5 and before.keys()==final.keys()
    name='rgn.navigation-service';assert outputs('focused',platform)[name]==final[name]
    assert outputs('portable',platform)[name]==final[name] and r['portable_rebuilt'] and r['portable_stdout_identical']
    red=outputs('red-final',platform)[name]
    assert 'terminal publication and observation survive refused diagnostic allocation' in red
    final[name]=re.sub(r'service_destination_contract_begin\n.*?service_destination_contract cases=30 categories=5 completions=30 allocation_refusals=18\n','',final[name],flags=re.S)
    final[name]=re.sub(r'controller_retirement_contract_begin\n.*?controller_retirement_contract cases=30 categories=5 published=24 abandoned=6\n','',final[name],flags=re.S)
    for name in before:
        assert before[name]==final[name] and len(before[name].splitlines())==r['old_lines'][name]
        assert sha(before[name].encode())==r['old_sha256'][name]
    assert sum(r['old_lines'].values())==12462
    assert all(r[k] for k in ['historical_identical','focused_final_identical','final_rebuild','red_final_witness'])
    for name,h in r['inputs'].items():assert sha(saved[f'portable-{platform}/source/{name}'].replace(b'\r\n',b'\n'))==h
    for name,h in r['final_inputs'].items():assert sha(saved[f'final-{platform}/source/{name}'].replace(b'\r\n',b'\n'))==h
    assert [n for n,h in r['inputs'].items() if h!=r['final_inputs'][n]]==['modules/rgn-engine/tests/include/rgn/test/service_destination_publication_contract.h']
    name='modules/rgn-engine/src/engine/session/execution/movement_departure.cpp'
    assert saved[f'red-final-{platform}/source/{name}'].replace(b'\r\n',b'\n')==saved[f'before-{platform}/source/{name}'].replace(b'\r\n',b'\n')
reviews=json.loads(saved['review-qualified.json']);formats=json.loads(saved['format.json'])
assert len(reviews)==8 and len(formats)==4 and all(r['returncode']==0 for r in reviews)
for row in reviews:
    assert row['lf_sha256']==q['windows']['inputs'][row['source']]==q['linux']['inputs'][row['source']]
    assert any(f['source']==row['source'] and f['lf_sha256']==row['lf_sha256'] and f['passed'] for f in formats)
render=json.loads(saved['render.json']);assert render['qualification_sha256']==sha(saved['qualification.json'])
for figure in render['figures']:
    family=figure['family'];raw=saved[family+'.csv'];assert figure['returncode']==0 and figure['csv_sha256']==sha(raw)
    assert figure['png_sha256']==sha((p/(family+'.png')).read_bytes())
    table=list(csv.reader(io.StringIO(raw.decode())));assert len(table)==6
    for category,row in enumerate(table[1:]):
        values=[]
        for platform in ['windows','linux']:
            cases=[c for c in q[platform][family+'_cases'] if int(c[2])==category]
            ok=sum(int(c[5 if family=='terminal' else 3]) for c in cases)
            other=sum(int(c[4]) for c in cases) if family=='terminal' else len(cases)-ok
            values.extend([ok,other])
        assert list(map(int,row[1:]))==values
storage=json.loads((p/'storage.json').read_text());assert storage['logical_bytes']<=16*1024*1024 and not storage['linux']['present']
print('Verified5 CTests/OS;30 terminal/30 retirement cases;18 allocation refusals;12462 old lines exact;old-object witness;8 reviews;two measured tables.')
