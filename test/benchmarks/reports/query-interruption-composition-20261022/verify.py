"""Verify bounded interruption composition evidence; --current checks the maintained sources."""
from pathlib import Path
import argparse,hashlib,json,re,zipfile

def facts(value,excluded):
    if isinstance(value,dict):return {key:facts(item,excluded) for key,item in value.items() if key not in excluded}
    if isinstance(value,list):return [facts(item,excluded) for item in value]
    return value

def digest(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False).encode()).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--current',action='store_true');args=parser.parse_args()
    folder=Path(__file__).resolve().parent;proof=json.loads((folder/'qualification.json').read_text())
    archive=folder/'evidence.zip';parent=folder.parent/proof['parent']/'evidence.zip'
    assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
    assert hashlib.sha256(parent.read_bytes()).hexdigest()==proof['parent_archive_sha256']
    with zipfile.ZipFile(archive) as bundle,zipfile.ZipFile(parent) as previous:
        assert set(bundle.namelist())=={row['path'] for row in proof['files']}
        for row in proof['files']:
            data=bundle.read(row['path']);assert len(data)==row['bytes'] and hashlib.sha256(data).hexdigest()==row['sha256'],row['path']
        for host in ['windows','linux']:
            assert json.loads(bundle.read(host+'/regression.json'))['passed']
            totals=re.search(r'100% tests passed[^\n]*out of (\d+)',bundle.read(host+'/tests.log').decode())
            assert totals and int(totals.group(1))==77
            log=bundle.read(host+'/java.log').decode()
            assert 'RGN Java binding test suite passed' in log and 'verifyPublication' in log
            comparison=json.loads(bundle.read('studio/'+host+'-comparison.json'))
            assert comparison['passed'] and len(comparison['rows'])==50
            assert comparison['parent_archive_sha256']==proof['parent_archive_sha256']
            for row in comparison['rows']:
                rebuilt=facts(json.loads(previous.read(row['parent_entry'])),set(comparison['excluded_cpu_names']))
                assert row['equal'] and digest(rebuilt)==row['facts_sha256']
                for change in row['telemetry']:
                    owner=rebuilt
                    for key in change['path'][:-1]:owner=owner[key]
                    owner[change['path'][-1]]=change['value']
                assert digest(rebuilt)==row['complete_json_sha256']
        review=json.loads(bundle.read('review/qualification.json'))
        assert review['passed'] and len(review['stages'])==18 and all(row['exit_code']==0 for row in review['stages'])
        for role in ['0-candidate','1-candidate','2-candidate']:
            assert next(row['value'] for row in review['cognition'][role] if row['function']=='inheritQueryInterruption')==1
        contracts={'inheritedDeadlines','inheritedSignals','inheritedOwnership','interruptionQuotaScopes'}
        tested=[row for row in review['cognition']['2-candidate'] if row['function'] in contracts]
        assert {row['function'] for row in tested}==contracts and max(row['value'] for row in tested)<=25
        equivalent=json.loads(bundle.read('equivalence/qualification.json'))
        assert equivalent['passed'] and len(equivalent['rows'])==6 and sum(row['replacements'] for row in equivalent['rows'])==7
        assert all(row['only_contracted_body_substitution'] for row in equivalent['rows'])
        assert json.loads(bundle.read('memory/qualification.json'))['passed']
        assert b'ERROR SUMMARY: 0 errors' in bundle.read('memory/memcheck.log')
        assert json.loads(bundle.read('docs/checks.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                assert (root/source).read_bytes().replace(b'\r\n',b'\n')==bundle.read('sources/'+source).replace(b'\r\n',b'\n'),source
    print('Verified: 77 contracts/OS, FFM/publication, 18 review stages, seven exact substitutions, Memcheck and 50 reconstructed complete Studio reports/OS; interruption scope only.')

if __name__=='__main__':main()
