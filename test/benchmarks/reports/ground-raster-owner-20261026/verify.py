from pathlib import Path
from zipfile import ZipFile
import hashlib, json, re, sys
base = Path(__file__).resolve().parent
root = base.parents[3]
sha = lambda b: hashlib.sha256(b).hexdigest()
q = json.loads((base/'qualification.json').read_text())
assert sha((base/'evidence.zip').read_bytes()) == q['archive_sha256']
with ZipFile(base/'evidence.zip') as z:
    manifest = json.loads(z.read('members.json'))
    assert len(z.namelist()) == len(set(z.namelist())) == len(manifest)+1
    assert set(z.namelist()) == {'members.json'} | {r['name'] for r in manifest}
    for r in manifest:
        b = z.read(r['name']); assert len(b)==r['bytes'] and sha(b)==r['sha256']
    assert sum(r['bytes'] for r in manifest)==q['raw_bytes']
    for name, hashes in q['sources'].items():
        assert sha(z.read('source-before/'+name))==hashes['before']
        assert sha(z.read('source-after/'+name))==hashes['after']
        if '--check-source' in sys.argv:
            assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==hashes['normalized'], name
    load = lambda name: json.loads(z.read('runs/'+name))
    for record in q['feedback'].values():
        r = load(record['path']); prefix='runs/'+record['path'].rsplit('/',1)[0]+'/'
        assert r['passed'] and all(s['passed'] for s in r['stages'])
        assert f"100% tests passed, 0 tests failed out of {record['count']}".encode() in z.read(prefix+'tests.log')
        xml=z.read(prefix+'tests.xml')
        assert b'stream_planar_frame_cases=48' in xml and b'stream_raster_preparation_cases=135' in xml
        if record['count']==14: assert b'BUILD SUCCESSFUL' in z.read(prefix+'java.log')
    component=load('component-old/result.json')
    assert component['exit_code']==1 and len(component['rows'])==6
    assert component['frame_failures']==component['partial_failures']==component['empty_failures']==48
    assert component['baseline_failures']==component['refusal_failures']==0
    red=load(q['corner_red']); prefix='runs/'+q['corner_red'].rsplit('/',1)[0]+'/'
    assert not red['passed'] and next(s for s in red['stages'] if s['name']=='build')['passed']
    assert z.read(prefix+'tests.log').count(b'capture union must not retain a triangle outside both resolutions')==1
    assert load('strict/results.json')['passed'] and len(load('strict/results.json')['rows'])==5
    for directory in ['corpus','windows-corpus']:
        current=load(directory+'/classification.json'); old=load(directory+'-initial/classification.json')
        assert len(current['configurations'])==6
        assert all(a['summaries']==b['summaries'] for a,b in zip(current['configurations'],old['configurations'],strict=True))
        assert all(c['exit_code']==0 and not c['classifications'] for c in current['configurations'])
        sums={key:sum(int(s[key]) for c in current['configurations'] for s in c['summaries']) for key in q['external'][directory]}
        assert sums==q['external'][directory] and sums['queries']==1536 and sums['extra_routes']==4
        assert sums['action_differences']==37 and sums['lost_routes']==sums['unsupported_points']==sums['query_errors']==0
    assert all(r['exit_code']==0 and len(r['audits'])==2 and all(a['graph_status']==0 and not a['graph_reachable'] and a['cross_endpoint_status']==0 for a in r['audits']) for r in load('residuals/result.json')['rows'])
    memory=load('memory-configuration-final/report/regression.json')
    assert memory['passed'] and memory['memory'][0]['allocations']==memory['memory'][0]['frees']==843739
    log=z.read('runs/memory-configuration-final/ground-build-configuration-memcheck.log')
    assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
    first=load('bench-measure/regression.json'); final=load('bench-measure-optimized/regression.json')
    assert not first['passed'] and first['failures']==[dict(name='ground-streaming',kind='controlled-timing',verdict='limit_exceeded')]
    build=load('bench-build/regression.json')
    assert build['passed'] and build['changed']==['ground-streaming'] and len(build['links'])==20
    assert all(r['reference']==r['candidate'] for r in build['objects'].values())
    assert final['passed'] and not final['failures'] and len([s for s in final['stages'] if s['name'].startswith('contract-')])==21
    entry=final['benchmarks']['ground-streaming']
    assert entry['timing']['passed'] and entry['internal_timer']['passed'] and entry['internal_timer']['ceiling_ms']==320
    assert b'checked=8100 ready=1500 empty=3300 budget=1980 invalid=1320 violations=0' in z.read('recipes/enclosure.stdout')
assert set(q['visuals'])=={'timing.png','flame-before.svg','flame-after.svg'}
for name, digest in q['visuals'].items():
    content=(base/name).read_bytes()
    if name.endswith('.svg'): content=content.replace(b'\r\n',b'\n')
    assert sha(content)==digest
cleanup=json.loads((base/'cleanup.json').read_text())
assert sha((base/'cleanup.json').read_bytes().replace(b'\r\n',b'\n'))==q['cleanup_normalized_sha256']
assert cleanup['confirmed_removed'] and cleanup['linux']['confirmed_removed']
assert cleanup['windows_removed_bytes']==sum(r['bytes'] for r in cleanup['windows_files'])==160138601
assert cleanup['linux']['removed_bytes']==sum(r['bytes'] for r in cleanup['linux']['removed'])==109915067
assert cleanup['linux']['retained_benchmark']==q['retained_benchmark']
print('Verified: owned frame, exact capture union, native/ports, corpus, memory, preserved rejected timing and final controlled gates.')
