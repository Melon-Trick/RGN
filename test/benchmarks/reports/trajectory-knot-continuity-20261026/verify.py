"""Verify the retained scope, without claiming universal trajectory validity."""
from pathlib import Path
import argparse,hashlib,json,struct,zipfile,re
parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args();folder=Path(__file__).parent;root=folder.resolve().parents[3];q=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
def decode(data):
 offset=0;rows=[];floats=0
 for case in range(360):
  first=offset;h=struct.unpack_from('<6I',data,offset);offset+=24;assert h[0]<12 and h[1]<5
  for i in range(h[5]*7+17 if h[4]==0 else 0):
   flag=struct.unpack_from('<I',data,offset)[0];offset+=4;assert flag in (0,1)
   if flag:offset+=48;floats+=12 if h[1]!=4 else 0
  rows.append((h,data[first:offset]))
 assert offset==len(data)
 return rows,floats
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for name,row in q['reports'].items():
  result=json.loads(z.read(row['path']));assert result['passed']==(name!='before')
  if name.startswith('after-'):assert len(result['selected_tests'])==6
  if name.startswith('imports-'):assert result['selected_tests']==['rgn.trajectory-shape']
 before=[json.loads(x) for x in z.read('fields-linux/reference.jsonl').decode().splitlines()];after=[json.loads(x) for x in z.read('fields-linux/candidate.jsonl').decode().splitlines()];windows=[json.loads(x) for x in z.read('fields-windows-rows.jsonl').decode().splitlines()]
 assert len(before)==len(after)==len(windows)==360
 assert sum(x['missing_samples'] for x in before)==216 and sum(x['missing_samples'] for x in after)==sum(x['missing_samples'] for x in windows)==0
 a,_=decode(z.read('fields-linux/reference.bin'));b,n=decode(z.read('fields-linux/candidate.bin'));regular=[i for i,(h,_) in enumerate(a) if h[1]!=4]
 assert len(regular)==288 and all(a[i][1]==b[i][1] for i in regular) and n==122256
 assert len(q['strict'])==2 and all(x['exit_code']==0 for x in q['strict'])
 for host in ['windows','linux']:
  xml=z.read(q['reports']['imports-'+host]['path'].replace('regression.json','tests.xml')).decode()
  assert 'coincident_fitting_variants=864' in xml
 memory=z.read('memory/memcheck.log').decode();assert '49,903 allocs, 49,903 frees' in memory and 'in use at exit: 0 bytes' in memory and 'ERROR SUMMARY: 0 errors' in memory
 benchmark=json.loads(z.read('benchmark/regression.json'));entry=benchmark['benchmarks']['trajectory'];assert benchmark['passed'] and entry['timing']['passed'] and entry['timing']['reference_control']['passed'] and all(len(x)==8 for x in entry['samples'].values())
 assert hashlib.sha256(z.read('reference/attempt-before.o')).hexdigest()==benchmark['inputs']['old_owner_sha256']
if args.check_source:
 for name,sha in q['source_sha256'].items():assert hashlib.sha256((root/name).read_bytes()).hexdigest()==sha,name
print('Verified864variants/OS,sixdirectcontracts/OS,288curves122256bit-identicalfloatfields,strict/memoryandonecontrolledtrajectorybenchmark;globalcontinuityremainsopen.')
