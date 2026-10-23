"""Verify retained evidence offline; --check-source also checks this checkout's owned files."""
from pathlib import Path
import argparse, hashlib, io, json, tarfile, zipfile

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-source',action='store_true')
args=parser.parse_args()
folder=Path(__file__).resolve().parent
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
sha=lambda data:hashlib.sha256(data).hexdigest()
assert q['passed'] and len(q['categories'])==5
assert sha((folder/'evidence.zip').read_bytes())==q['evidence_zip_sha256']
with zipfile.ZipFile(folder/'evidence.zip') as z:
    manifest=json.loads(z.read('manifest.json'))
    assert set(z.namelist())==set(manifest)|{'manifest.json'}
    for name,row in manifest.items():
        data=z.read(name)
        assert len(data)==row['bytes'] and sha(data)==row['sha256'],name
    def read(name):return json.loads(z.read(name))
    sources=read('source-proof/manifest.json')
    for row in sources['rows']:
        for role in ['before','after']:
            if role+'_sha256' in row:
                assert sha(z.read('source-proof/'+role+'/'+row['path']))==row[role+'_sha256']
        if args.check_source:
            root=folder.parents[3];p=root/row['path']
            if row['status']=='deleted':assert not p.exists()
            else:assert sha(p.read_bytes().replace(b'\r\n',b'\n'))==row['after_sha256'],row['path']
    historical=read('histories-manifest.json')
    selected={}
    with tarfile.open(fileobj=io.BytesIO(z.read('histories.tar.xz')),mode='r:xz') as tar:
        members=tar.getmembers()
        assert {p.name for p in members}==set(historical)
        for p in members:
            assert p.isfile()
            data=tar.extractfile(p).read();r=historical[p.name]
            assert len(data)==r['bytes'] and sha(data)==r['sha256'],p.name
            if p.name.endswith(('/qualification.json','/reviewed.json')):selected[p.name]=json.loads(data)
    for host in ['windows','linux']:
        c=q['cohorts'][host];raw=selected[c['path']]
        assert raw['passed'] and len(raw['rows'])==12
        assert sum(row['results']['candidate']['arrived'] for row in raw['rows'])==36
        assert all(row['results']['reference']['navigation']=='failed' for row in raw['rows'])
        assert all(row['results'][role]['safety']['safety_passed'] for row in raw['rows'] for role in ['reference','candidate'])
        raw=selected[q['history'][host]['path']]
        assert raw['passed'] and len(raw['rows'])==35 and raw['bounded_arrivals']==192
        assert sum(row['advanced_to_cbs_refusal'] for row in raw['rows'])==3
        raw=read('drivers/'+q['formations'][host]['path'])
        assert raw['passed'] and len(raw['rows'])==131
    for name in ['review','memory']:
        raw=read(q[name]['path']);assert raw['passed']
    review=read(q['review']['path']);assert len(review['stages'])==18 and all(p['exit_code']==0 for p in review['stages'])
    memory=read(q['memory']['path']);assert len(memory['rows'])==3 and all(p['passed'] for p in memory['rows'])
    bench=read(q['benchmarks']['path']);assert not bench['passed']
    assert len(bench['rows'])==21 and sum(row['identical'] for row in bench['rows'])==19
    assert all(row['timing']['passed'] and row['timing']['reference_control']['passed'] for row in bench['benchmarks'].values())
    assert len(bench['failures'])==2 and all(row['name']=='ground-streaming' for row in bench['failures'])
    isolated=read(q['benchmarks']['isolated_path']);assert isolated['passed'] and all(row['passed'] for row in isolated['absolute'])
    assert isolated['benchmarks']['ground-streaming']['timing']['passed']
    profile=read(q['profile']['path']);assert profile['diagnostic_only'] and profile['delivered_samples']==703
    assert profile['lost_samples']==0 and profile['unknown_samples']==3 and not profile['complete_stacks']
    assert q['configuration']['schema_unchanged'] and q['configuration']['default_baseline_entries']==164
    assert q['limits']['ground_refusals_open']==9 and q['limits']['remaining_checked']==120 and q['limits']['remaining_open']==102
print('Five scoped categories verified; raw failures/limits retained; no global performance or Ground-completion claim.')
