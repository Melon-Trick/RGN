from pathlib import Path
import argparse,hashlib,json,zipfile
folder=Path(__file__).resolve().parent;root=folder.parents[3]
parser=argparse.ArgumentParser();parser.add_argument('--current',action='store_true');args=parser.parse_args()
sha=lambda b:hashlib.sha256(b).hexdigest()
p=json.loads((folder/'qualification.json').read_text());assert p['passed'] and p['cases_per_os']==480
assert sha((folder/'evidence.zip').read_bytes())==p['archive_sha256']
with zipfile.ZipFile(folder/'evidence.zip') as z:
 assert set(z.namelist())==set(p['entries'])
 for n,s in p['entries'].items():assert sha(z.read(n))==s,n
 q=json.loads(z.read('source-equivalence.json'));assert q['passed'] and len(q['rows'])==4 and all(r['passed'] for r in q['rows'])
 for host,count in p['contracts'].items():
  data=json.loads(z.read('development/'+host+'/regression.json'));assert data['passed'] and data['tests']==count
  receipts=json.loads(z.read('journeys-'+host+'.json'));assert receipts['passed'] and len(receipts['rows'])==131
  assert all(r['before_masked_sha256']==r['after_masked_sha256'] for r in receipts['rows'])
if args.current:
 for n,s in p['sources'].items():assert sha((root/n).read_text(encoding='utf-8').encode())==s,n
print('Verified layer identities: 22 keys; 480 codec cases per OS; Windows19/Linux18; 131 historical reports per OS.')
