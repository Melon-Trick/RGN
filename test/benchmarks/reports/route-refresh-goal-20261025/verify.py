"""Verify frozen route-refresh evidence without restoring binaries or rerunning navigation."""
from pathlib import Path
from zipfile import ZipFile
import csv,hashlib,io,json,re,sys,xml.etree.ElementTree as ET
base=Path(__file__).resolve().parent;root=base.parents[3]
sha=lambda data:hashlib.sha256(data).hexdigest()
receipt=json.loads((base/'evidence.json').read_text(encoding='utf-8'))
assert sha((base/'evidence.zip').read_bytes())==receipt['archive_sha256']
with ZipFile(base/'evidence.zip') as z:
    assert len(z.namelist())==len(set(z.namelist()))==receipt['files']==len(receipt['members'])
    assert set(z.namelist())=={r['name'] for r in receipt['members']}
    payload={r['name']:z.read(r['name']) for r in receipt['members']}
for row in receipt['members']:assert len(payload[row['name']])==row['bytes'] and sha(payload[row['name']])==row['sha256']
assert sum(map(len,payload.values()))==receipt['source_bytes']
load=lambda name:json.loads(payload[name])
all_payload={'evidence':payload}
q=json.loads((base/'qualification.json').read_text(encoding='utf-8'))
for name,hashes in q['sources'].items():
    for version,key in (('reference','reference'),('current','candidate')):assert sha(payload['sources/'+version+'/'+name])==hashes[key]
    if '--check-source' in sys.argv:assert sha((root/name).read_bytes())==hashes['candidate'],name
for p in q['protected']:assert sha(payload['protected/'+p['path']])==p['current_sha256']
for host,summary in q['hosts'].items():
    final=load('runs/'+summary['final']);after=load('runs/'+summary['after'])
    for run in (final,after):assert run['passed'] and run['tests']==8
    assert any(s['name']=='java' and s['passed'] for s in after['stages'])
    for name in (summary['final'],summary['after']):
        xml=ET.fromstring(payload['runs/'+name.rsplit('/',1)[0]+'/tests.xml'])
        cases=xml.findall('.//testcase');assert len(cases)==8 and not any(c.find(t) is not None for c in cases for t in ('failure','error','skipped'))
    corpus=load('runs/corpus/'+host+'/report/regression.json');assert corpus['passed']
    for scene in ('dungeon','undulating'):
        old=list(csv.DictReader(io.StringIO(payload['runs/corpus/'+host+'/reference-'+scene+'.csv'].decode())))
        new=list(csv.DictReader(io.StringIO(payload['runs/corpus/'+host+'/candidate-'+scene+'.csv'].decode())))
        keys=lambda rows:{(r['edited'],r['reverse'],r['request']) for r in rows}
        assert keys(old)==keys(new) and len(keys(new))==(44 if scene=='dungeon' else 48)
        assert {(r['edited'],r['reverse']) for r in new}=={('0','0'),('0','1'),('1','0'),('1','1')}
        assert all(float(r['terminal_error'])>0 for r in old) and all(float(r['terminal_error'])==0 and r['searched']=='0' for r in new)
        historical=next(r for r in corpus['historical'] if r['scene']==scene)
        assert 'compared=192' in historical['stdout'] and len(historical['groups'])==16
    assert all(r['exit_code']==(1 if r['version']=='reference' else 0) for r in corpus['dynamic'])
red=load('producers/reference-red.json');assert red['exit_code']==1 and red['terminal_failures']==96 and red['join_failures']==24
strict=load('runs/strict/results.json');assert strict['passed'] and len(strict['rows'])==3 and all(r['exit_code']==0 for r in strict['rows'])
memory=load('runs/memory/report/regression.json');assert memory['passed'] and memory['memory']==q['memory']
for r in memory['memory']:
    text=payload['runs/memory/'+r['name']+'-memcheck.log'].decode();assert 'ERROR SUMMARY: 0 errors' in text and 'in use at exit: 0 bytes in 0 blocks' in text and r['allocations']==r['frees']
bench=load('runs/bench/report/regression.json');assert bench['passed'] and all(s['passed'] for s in bench['stages'])
assert len([s for s in bench['stages'] if s['name'].startswith('contract-') and s['name']!='contract-link-publication'])==20
link=load('runs/link-contract/results.json');assert link['exit_code']==0 and link['command'][-1]=='--link-publication'
assert sum(r['reference_sha256']==r['candidate_sha256'] for r in bench['links'].values())==19
measurement=bench['benchmarks']['navigation-pipeline'];assert measurement['timing']['verdict']=='passed' and measurement['timing']['reference_control']['passed']
assert all(len(rows)==8 for rows in measurement['samples'].values()) and measurement['checked_metrics']==15
assert sha((base/'refresh.png').read_bytes())==q['image_sha256']
for stem in ('lab-control','control-producers','retention-supplement'):
    manifest=json.loads((base/(stem+'.json')).read_text(encoding='utf-8'))
    assert sha((base/(stem+'.zip')).read_bytes())==manifest['archive_sha256']
    with ZipFile(base/(stem+'.zip')) as z:
        assert len(z.namelist())==len(set(z.namelist()))==manifest['files']
        items={r['name']:z.read(r['name']) for r in manifest['members']}
    for row in manifest['members']:assert len(items[row['name']])==row['bytes'] and sha(items[row['name']])==row['sha256']
    all_payload[stem]=items
    if stem=='lab-control':
        for host in ('windows','linux'):
            control=json.loads(items['contracts/'+host+'/results.json'])
            assert len(control['tests'])==13 and sum(t['exit_code']==0 for t in control['tests'])==11
            assert sorted(t['name'] for t in control['tests'] if t['exit_code'])==q['lab_control'][host]['refused']
            for name,checks in q['lab_control'][host]['summary_checks'].items():
                summary=json.loads(items['contracts/'+host+'/artifacts/'+name+'/summary.json'])
                assert summary['checks']==checks and checks['goal_reached']
generated={r['sha256'] for r in q['rebuildable']}|set(load('producers/before.json')['libraries'].values())
for host in ('windows','linux'):
    retired=json.loads((base/('retirement-'+host+'.json')).read_text(encoding='utf-8'))
    assert retired['removed'] and retired['bytes']==sum(r['bytes'] for r in retired['files'])
    for row in retired['files']:
        if 'archive' in row:
            data=all_payload[row['archive']][row['member']];assert len(data)==row['bytes'] and sha(data)==row['sha256']
        else:assert row['sha256'] in generated
if '--check-reference' in sys.argv:
    reference=json.loads((base/'observation-reference.json').read_text(encoding='utf-8'))
    for row in reference['references'].values():assert sha((root/row['reference_relative']).read_bytes())==row['sha256']
    for name,digest in reference['libraries'].items():assert sha((root/name).read_bytes())==digest
print('Verified: sources, regressions, C/Java, strict, memory, Recast, 21 benchmarks and inspected image.')
