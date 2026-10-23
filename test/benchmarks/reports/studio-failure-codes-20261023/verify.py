from pathlib import Path
import argparse,hashlib,json,zipfile
folder=Path(__file__).resolve().parent;root=folder.parents[3]
parser=argparse.ArgumentParser();parser.add_argument('--current',action='store_true');args=parser.parse_args()
sha=lambda b:hashlib.sha256(b).hexdigest()
p=json.loads((folder/'qualification.json').read_text());assert p['passed'] and p['causes']==42 and p['value_cases_per_os']==392
assert p['contracts']=={'windows':52,'linux':51}
assert sha((folder/'evidence.zip').read_bytes())==p['archive_sha256']
with zipfile.ZipFile(folder/'evidence.zip') as z:
 assert set(z.namelist())==set(p['entries'])
 for n,h in p['entries'].items():assert sha(z.read(n))==h,n
 source=json.loads(z.read('scripts/source-equivalence.json'));assert source['passed'] and len(source['rows'])==13 and all(r['passed'] for r in source['rows'])
 for host,count in p['contracts'].items():
  data=json.loads(z.read('development/'+host+'/regression.json'));assert data['passed'] and data['tests']==count
  a,b=[z.read('probe/'+host+'/'+role+'.txt') for role in ['before','after']]
  assert a==b and len(a.splitlines())==392
  receipts=json.loads(z.read('journeys-'+host+'.json'));assert receipts['passed'] and len(receipts['rows'])==131
  assert all(r['before_masked_sha256']==r['after_masked_sha256'] for r in receipts['rows'])
 mem=z.read('probe/linux/memcheck.log').decode();assert 'ERROR SUMMARY: 0 errors' in mem and 'in use at exit: 0 bytes in 0 blocks' in mem
if args.current:
 for n,h in p['sources'].items():assert sha((root/n).read_text(encoding='utf-8').encode())==h,n
print('Verified typed failure identities: 42 causes; 392 before/after receipts per OS; Windows52/Linux51; 131 historical reports per OS; Memcheck clean.')
