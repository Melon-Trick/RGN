"""Verify retained receipts without restoring binaries or running a build."""
from pathlib import Path
import hashlib,json,re,sys
from zipfile import ZipFile

base=Path(__file__).resolve().parent;root=base.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
archives={}
for name in ('evidence','benchmark-metadata'):
    receipt=json.loads((base/(name+'.json')).read_text(encoding='utf-8'))
    path=base/(name+'.zip');assert digest(path.read_bytes())==receipt['archive_sha256']
    with ZipFile(path) as z:
        assert len(z.namelist())==len(set(z.namelist()))==len(receipt['members'])==receipt['files']
        assert set(z.namelist())=={r['name'] for r in receipt['members']}
        data={r['name']:z.read(r['name']) for r in receipt['members']}
        for row in receipt['members']:
            assert len(data[row['name']])==row['bytes'] and digest(data[row['name']])==row['sha256']
        assert sum(map(len,data.values()))==receipt['source_bytes']
        archives[name]=data
evidence=archives['evidence'];q=json.loads((base/'qualification.json').read_text(encoding='utf-8'))
assert 'Ran 13 tests' in evidence['producers/red-final.log'].decode(errors='replace')
assert 'FAILED (failures=7)' in evidence['producers/red-final.log'].decode(errors='replace')
for host,row in q['hosts'].items():
    retry=json.loads(evidence[host+'/retry.json']);assert retry['passed'] and retry['before']==retry['after'] and retry['sdk_copies']==0
    key=row['report'].replace('\\','/');run=json.loads(evidence[key]);assert run['passed'] and run['performance_gate'] is False
    log=evidence[key.rsplit('/',1)[0]+'/python.log'].decode(errors='replace')
    assert int(re.findall(r'Ran (\d+) tests',log)[-1])==row['tests']==213
    assert int(re.findall(r'OK \(skipped=(\d+)\)',log)[-1])==row['skipped']
    assert row['passed']+row['skipped']==row['tests']
links=json.loads(archives['benchmark-metadata']['bench/report/regression.json'])['links']
identities={Path(r['reference']).name:r['reference_sha256'] for r in links.values()}
for host in ('windows','linux'):
    retirement=json.loads((base/('retirement-'+host+'.json')).read_text(encoding='utf-8'))
    assert retirement['removed'] and retirement['bytes']==sum(r['bytes'] for r in retirement['files'])==q['retired'][host]
    for row in retirement['files']:
        if row['basis'].startswith('bench/'):
            data=archives['benchmark-metadata'][row['basis']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
        else:assert row['sha256']==identities[Path(row['path'].replace('\\','/')).name]
for name,sha in q['source_hashes'].items():
    assert digest(evidence['sources/'+name])==sha
    # Git's text checkout policy can translate CRLF/LF in these four tool/docs
    # files. Accept only that byte conversion for current text; retained archive
    # members, binary identities and all retirement proofs stay byte-exact.
    if '--check-source' in sys.argv:
        assert (root/name).read_bytes().replace(b'\r\n',b'\n')==evidence['sources/'+name].replace(b'\r\n',b'\n'),name
for path in base.glob('retirement-feedback-*.json'):
    retirement=json.loads(path.read_text(encoding='utf-8'))
    assert retirement['removed'] and retirement['bytes']==sum(r['bytes'] for r in retirement['files'])
    for row in retirement['files']:
        data=archives[row['archive']][row['member']]
        assert len(data)==row['bytes'] and digest(data)==row['sha256']
print('Verified: two archives, both retry fixtures, tools feedback, red regression and exact retirement receipts.')
