"""Verify the bounded catalog refactor evidence; --current checks maintained source bodies."""
from pathlib import Path
import argparse,hashlib,json,re,zipfile

def facts(value,excluded):
    if isinstance(value,dict):return {key:facts(item,excluded) for key,item in value.items() if key not in excluded}
    if isinstance(value,list):return [facts(item,excluded) for item in value]
    return value

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current',action='store_true');args=parser.parse_args()
    folder=Path(__file__).resolve().parent
    proof=json.loads((folder/'qualification.json').read_text())
    archive=folder/'evidence.zip'
    assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest()==proof['archive_sha256']
    with zipfile.ZipFile(archive) as bundle:
        assert set(bundle.namelist())=={item['path'] for item in proof['files']}
        for item in proof['files']:
            data=bundle.read(item['path'])
            assert len(data)==item['bytes'] and hashlib.sha256(data).hexdigest()==item['sha256'],item['path']
        for label,count in [('windows',38),('linux',38),('windows-product',23),
                            ('windows-final',3),('linux-final',3)]:
            assert json.loads(bundle.read(label+'/regression.json'))['passed'],label
            totals=re.search(r'100% tests passed[^\n]*out of (\d+)',bundle.read(label+'/tests.log').decode())
            assert totals and int(totals.group(1))==count,label
        for label in ['windows','linux']:
            log=bundle.read(label+'/java.log').decode()
            assert 'RGN Java binding test suite passed' in log and 'verifyPublication' in log
        review=json.loads(bundle.read('review/repair.json'))
        assert review['passed'] and review['source_body_unchanged']
        body=lambda data:b'\n'.join(line for line in data.replace(b'\r\n',b'\n').splitlines() if not line.startswith(b'#include '))
        assert body(bundle.read('review/repair/before.cpp'))==body(bundle.read('review/repair/after.cpp'))
        assert all(row['value']<=25 for row in review['new_runtime_functions'])
        assert review['producer_cognitive_complexities']==[24,25]
        for host in ['windows','linux']:
            comparison=json.loads(bundle.read('studio/'+host+'-comparison.json'))
            assert comparison['passed'] and len(comparison['rows'])==50
            for row in comparison['rows']:
                stem=row['group']+'/'+row['name']+'/report.json'
                old=json.loads(bundle.read('studio/reference/'+stem))
                new=json.loads(bundle.read('studio/'+host+'/'+stem))
                assert old['scene']==new['scene']
                assert facts(old,set(comparison['excluded_cpu_names']))==facts(new,set(comparison['excluded_cpu_names']))
        for host in ['windows','linux']:
            assert json.loads(bundle.read('replay/'+host+'/qualification.json'))['passed']
        if args.current:
            root=folder.parents[3]
            for source in proof['sources']:
                normalize=lambda data:data.replace(b'\r\n',b'\n')
                assert normalize((root/source).read_bytes())==normalize(bundle.read('sources/'+source)),source
    print('Verified: 38 contracts/OS, Java/publication, 23 Studio contracts, final include repair, 50 historical reports/OS; bounded architecture scope.')

if __name__=='__main__':main()
