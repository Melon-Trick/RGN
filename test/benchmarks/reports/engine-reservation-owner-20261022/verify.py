"""Verify the bounded Engine reservation ownership extraction; --current checks sources too."""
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
        assert json.loads(bundle.read('baseline/regression.json'))['passed']
        assert b'100% tests passed' in bundle.read('baseline/tests.log')
        assert bundle.read('baseline/before.cpp').replace(b'\r\n',b'\n')==bundle.read('review/reference-0.cpp').replace(b'\r\n',b'\n')
        for host in ['windows','linux']:
            assert json.loads(bundle.read(host+'/regression.json'))['passed']
            totals=re.search(r'100% tests passed[^\n]*out of (\d+)',bundle.read(host+'/tests.log').decode())
            assert totals and int(totals.group(1))==78
            log=bundle.read(host+'/java.log').decode()
            assert 'RGN Java binding test suite passed' in log and 'verifyPublication' in log
            replay=json.loads(bundle.read('replay/'+host+'/qualification.json'))
            assert replay['passed'] and replay['exit_code']==0 and replay['callback_cases']==10 and replay['observable_output_equal'] and replay['adapter_cases']==16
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
        assert review['passed'] and len(review['stages'])==12 and all(row['exit_code']==0 for row in review['stages'])
        for role,expected in [('0-reference',56),('0-candidate',4)]:
            assert next(row['value'] for row in review['cognition'][role] if row['function']=='reconcileReservations')==expected
        units=review['cognition']['0-candidate'];first=next(i for i,row in enumerate(units) if row['function']=='run')
        assert max(row['value'] for row in units[first:])==10
        memory=json.loads(bundle.read('memory/comparison.json'))
        assert memory['comparison_passed'] and not memory['memory_passed']
        assert memory['observable_output_equal'] and memory['trajectories_equal']
        assert proof['memory_qualification']=='open-inherited-cbs-diagnostic'
        assert bundle.read('baseline/before.cpp').replace(b'\r\n',b'\n')==bundle.read('memory/reference.cpp').replace(b'\r\n',b'\n')
        for role in ['reference','candidate','candidate-precise']:
            log=bundle.read('memory/'+role+'.memcheck.log')
            assert b'ERROR SUMMARY: 8 errors from 1 contexts' in log
            assert b'(suppressed: 0 from 0)' in log
            assert b'in use at exit: 0 bytes in 0 blocks' in log
        assert bundle.read('memory/reference.csv')==bundle.read('memory/candidate.csv')
        assert json.loads(bundle.read('docs/checks.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                assert (root/source).read_bytes().replace(b'\r\n',b'\n')==bundle.read('sources/'+source).replace(b'\r\n',b'\n'),source
    print('Verified: 78 contracts/OS, FFM/publication, 12 review stages, 16 common adapter cases plus ten callback cases, edited-world replay and 50 reconstructed complete Studio reports/OS; bounded ownership scope. Memory qualification OPEN: eight inherited CBS alerts reproduced before/after and with precise instrumentation; no suppression.')

if __name__=='__main__':main()
