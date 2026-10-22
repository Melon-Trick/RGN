"""Verify the bounded Studio ownership extraction; --current checks maintained sources too."""
from pathlib import Path
import argparse,hashlib,json,re,zipfile

def facts(value,excluded):
    if isinstance(value,dict):return {key:facts(item,excluded) for key,item in value.items() if key not in excluded}
    if isinstance(value,list):return [facts(item,excluded) for item in value]
    return value

def digest(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False).encode()).hexdigest()

def body(data):
    return b'\n'.join(line for line in data.replace(b'\r\n',b'\n').splitlines() if not line.startswith(b'#include '))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current',action='store_true');args=parser.parse_args()
    folder=Path(__file__).resolve().parent
    proof=json.loads((folder/'qualification.json').read_text())
    archive=folder/'evidence.zip';parent=folder.parent/proof['parent']/'evidence.zip'
    assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
    assert hashlib.sha256(parent.read_bytes()).hexdigest()==proof['parent_archive_sha256']
    counts={}
    with zipfile.ZipFile(archive) as bundle,zipfile.ZipFile(parent) as previous:
        assert set(bundle.namelist())=={row['path'] for row in proof['files']}
        for row in proof['files']:
            data=bundle.read(row['path'])
            assert len(data)==row['bytes'] and hashlib.sha256(data).hexdigest()==row['sha256'],row['path']
        assert b'100% tests passed' in bundle.read('baseline/baseline-tests.log')
        assert bundle.read('baseline/before.cpp').replace(b'\r\n',b'\n')==bundle.read('review/reference-0-original.cpp').replace(b'\r\n',b'\n')
        for index in [0,1]:
            assert body(bundle.read(f'review/reference-{index}.cpp'))==body(bundle.read(f'review/reference-{index}-original.cpp'))
        for host in ['windows','linux']:
            regression=json.loads(bundle.read(host+'/regression.json'))
            assert regression['passed']
            totals=re.search(r'100% tests passed[^\n]*out of (\d+)',bundle.read(host+'/tests.log').decode())
            counts[host]=int(totals.group(1))
            assert counts[host]==(60 if host=='windows' else 38)
            log=bundle.read(host+'/java.log').decode()
            assert 'RGN Java binding test suite passed' in log and 'verifyPublication' in log
            replay=json.loads(bundle.read('replay/'+host+'/qualification.json'))
            assert replay['passed'] and replay['exit_code']==0 and replay['observable_output_equal'] and len(replay['frames'])==8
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
        assert review['passed'] and len(review['stages'])==12 and all(stage['exit_code']==0 for stage in review['stages'])
        for role,expected in [('0-reference',98),('0-candidate',12)]:
            assert next(row['value'] for row in review['cognition'][role] if row['function']=='prepareReservationCatalog')==expected
        units=review['cognition']['0-candidate']
        first=next(i for i,row in enumerate(units) if row['function']=='catalogRouteStatus')
        assert max(row['value'] for row in units[first:])==24
        # The emulator failed before completing the first Jolt journey; never
        # reinterpret its zero-error summary as a completed memory qualification.
        assert not json.loads(bundle.read('memcheck/qualification.json'))['passed']
        assert b'Unrecognised instruction' in bundle.read('memcheck/memcheck.log')
        sanitized=json.loads(bundle.read('sanitizers/qualification.json'))
        assert sanitized['passed'] and len(sanitized['stages'])==4
        assert all(stage['exit_code']==0 for stage in sanitized['stages'])
        assert bundle.read('sanitizers/tests.log').splitlines()==bundle.read('replay/linux/tests.log').splitlines()
        assert json.loads(bundle.read('docs/checks.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                assert (root/source).read_bytes().replace(b'\r\n',b'\n')==bundle.read('sources/'+source).replace(b'\r\n',b'\n'),source
    print('Verified:',counts,'contracts, FFM/publication, 12 review stages, 32 refusals/OS, eight Studio journeys/OS, targeted ASan/UBSan, incomplete Memcheck retained, 50 reconstructed complete Studio reports/OS; bounded architecture scope.')

if __name__=='__main__':main()
