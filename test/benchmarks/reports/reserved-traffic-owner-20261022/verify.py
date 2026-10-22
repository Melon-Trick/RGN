"""Verify bounded reserved-traffic ownership, full replays and retained memory evidence."""
from pathlib import Path
import argparse,hashlib,json,re,zipfile,xml.etree.ElementTree as ET
def digest(value):return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False).encode()).hexdigest()
def facts(value,excluded):
    if isinstance(value,dict):return {key:facts(item,excluded) for key,item in value.items() if key not in excluded}
    if isinstance(value,list):return [facts(item,excluded) for item in value]
    return value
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
        expected=ET.fromstring(bundle.read('baseline/tests.xml')).find('testcase/system-out').text.splitlines()
        assert bundle.read('baseline/before.cpp').replace(b'\r\n',b'\n')==bundle.read('review/reference-0.cpp').replace(b'\r\n',b'\n')
        for host in ['windows','linux']:
            assert json.loads(bundle.read(host+'/regression.json'))['passed']
            assert re.search(rb'100% tests passed[^\n]*out of 78',bundle.read(host+'/tests.log'))
            java=bundle.read(host+'/java.log');assert b'RGN Java binding test suite passed' in java and b'verifyPublication' in java
            replay=json.loads(bundle.read('replay/'+host+'/qualification.json'));assert replay['passed'] and replay['new_attempt_assertions']==8
            assert bundle.read('replay/'+host+'/tests.log').decode().splitlines()==expected
            comparison=json.loads(bundle.read('studio/'+host+'-comparison.json'));assert comparison['passed'] and len(comparison['rows'])==50
            for row in comparison['rows']:
                rebuilt=facts(json.loads(previous.read(row['parent_entry'])),set(comparison['excluded_cpu_names']))
                assert row['equal'] and digest(rebuilt)==row['facts_sha256']
                for change in row['telemetry']:
                    owner=rebuilt
                    for key in change['path'][:-1]:owner=owner[key]
                    owner[change['path'][-1]]=change['value']
                assert digest(rebuilt)==row['complete_json_sha256']
        review=json.loads(bundle.read('review/qualification.json'));assert review['passed'] and len(review['stages'])==12 and all(row['exit_code']==0 for row in review['stages'])
        for role,expected_cognition in [('0-reference',28),('0-candidate',5)]:
            assert next(row['value'] for row in review['cognition'][role] if row['function']=='reconsiderReservations')==expected_cognition
        memory=json.loads(bundle.read('memory/qualification.json'));assert memory['passed'] and not memory['timed_out']
        log=bundle.read('memory/memcheck.log');assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
        assert b'11,930,305 allocs, 11,930,305 frees' in log and b'suppressed: 0 from 0' in log
        assert bundle.read('memory/stdout.log').decode().splitlines()==ET.fromstring(bundle.read('baseline/tests.xml')).find('testcase/system-out').text.splitlines()
        assert b'timed out after 300 seconds' in bundle.read('memory/initial-timeout.log')
        assert json.loads(bundle.read('docs/checks.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                assert (root/source).read_bytes().replace(b'\r\n',b'\n')==bundle.read('sources/'+source).replace(b'\r\n',b'\n'),source
    print('Verified: 78 contracts/OS and FFM/publication, 12 review stages, eight new assertions before/after, four complete traffic journeys with identical output, full Memcheck zero errors/leaks after retained inconclusive timeout, 50 complete Studio reports/OS. Whole migration remains open.')
if __name__=='__main__':main()
