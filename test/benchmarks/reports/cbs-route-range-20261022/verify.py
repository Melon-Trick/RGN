"""Verify optional-route representation, retained diagnostics and bounded qualification."""
from pathlib import Path
import argparse,hashlib,json,re,zipfile

def digest(value):return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False).encode()).hexdigest()
def facts(value,excluded):
    if isinstance(value,dict):return {key:facts(item,excluded) for key,item in value.items() if key not in excluded}
    if isinstance(value,list):return [facts(item,excluded) for item in value]
    return value
def normalize(data):return re.sub(rb'replan_ms=[0-9.eE+-]+',b'replan_ms=<cpu>',data).splitlines()
def code(data):return re.sub(rb'\s+',b'',re.sub(rb'//[^\n]*',b'',data))
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--current',action='store_true');args=parser.parse_args()
    folder=Path(__file__).resolve().parent;proof=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip';parent=folder.parent/proof['parent']/'evidence.zip'
    assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
    assert hashlib.sha256(parent.read_bytes()).hexdigest()==proof['parent_archive_sha256']
    with zipfile.ZipFile(archive) as bundle,zipfile.ZipFile(parent) as previous:
        assert set(bundle.namelist())=={row['path'] for row in proof['files']}
        for row in proof['files']:
            data=bundle.read(row['path']);assert len(data)==row['bytes'] and hashlib.sha256(data).hexdigest()==row['sha256'],row['path']
        assert json.loads(bundle.read('baseline/regression.json'))['passed']
        for label in ['baseline','final-windows','final-linux']:
            xml=bundle.read(label+'/tests.xml')
            assert b'rgn.cbs-domain-contracts' in xml
            assert json.loads(bundle.read(label+'/regression.json'))['passed']
        for host in ['windows','linux']:
            domain=bundle.read('domain/'+host+'/tests.log')
            assert b'departure selected range cases=40' in domain and b'departure_search_cases=27648' in domain
            assert json.loads(bundle.read('domain/'+host+'/qualification.json'))['passed']
            assert json.loads(bundle.read(host+'/regression.json'))['passed']
            assert re.search(rb'100% tests passed[^\n]*out of 78',bundle.read(host+'/tests.log'))
            java=bundle.read(host+'/java.log');assert b'RGN Java binding test suite passed' in java and b'verifyPublication' in java
            assert json.loads(bundle.read('replay/'+host+'/qualification.json'))['passed']
            assert normalize(bundle.read('replay/'+host+'/tests.log'))==normalize(bundle.read('reference/stdout.log'))
            comparison=json.loads(bundle.read('studio/'+host+'-comparison.json'));assert comparison['passed'] and len(comparison['rows'])==50
            for row in comparison['rows']:
                rebuilt=facts(json.loads(previous.read(row['parent_entry'])),set(comparison['excluded_cpu_names']))
                assert row['equal'] and digest(rebuilt)==row['facts_sha256']
                for change in row['telemetry']:
                    owner=rebuilt
                    for key in change['path'][:-1]:owner=owner[key]
                    owner[change['path'][-1]]=change['value']
                assert digest(rebuilt)==row['complete_json_sha256']
        review=json.loads(bundle.read('review/qualification.json'));assert review['passed'] and len(review['stages'])==6 and all(row['exit_code']==0 for row in review['stages'])
        assert b'ERROR SUMMARY: 8 errors from 1 contexts' in bundle.read('origin/memcheck.log')
        assert b'search.h:23' in bundle.read('origin/memcheck.log') and b'cmp' in bundle.read('origin/branch.asm')
        for label,file in [('private-range','memcheck.log'),('memory','memcheck.log')]:
            log=bundle.read(label+'/'+file);assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
            assert b'suppressed: 0 from 0' in log
        assert b'237,441 allocs, 237,441 frees' in bundle.read('memory/memcheck.log')
        assert bundle.read('memory/trajectories.csv')==bundle.read('reference/trajectories.csv')
        header=proof['sources'][0]
        assert code(bundle.read('sources/'+header))==code(bundle.read('private-range/include/rgn/motion/control/reservation/departure/search.h'))
        assert json.loads(bundle.read('docs/checks.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                assert (root/source).read_bytes().replace(b'\r\n',b'\n')==bundle.read('sources/'+source).replace(b'\r\n',b'\n'),source
    print('Verified: 40 boundary cases and 27648 exhaustive comparisons before/after, 78 contracts/OS plus final targeted tests, FFM/publication, six scoped review stages, original eight alerts and zero-error Memcheck after range normalization, unchanged trajectories and 50 complete Studio reports/OS. Migration remains open.')
if __name__=='__main__':main()
