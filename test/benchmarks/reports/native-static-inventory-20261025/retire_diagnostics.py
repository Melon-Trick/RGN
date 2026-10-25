"""Remove only exact closed scan duplicates; the verified ZIP retains every byte."""
from pathlib import Path
import hashlib,json,os,shutil,zipfile
root=Path.cwd();base=root/'build/native-lint-inventory-20261025';report=root/'test/benchmarks/reports/native-static-inventory-20261025'
q=json.loads((report/'qualification.json').read_text(encoding='utf-8'));payload=report/'evidence.zip'
assert hashlib.sha256(payload.read_bytes()).hexdigest()==q['evidence_sha256']
with zipfile.ZipFile(payload) as z:
 expected={n:{'bytes':z.getinfo(n).file_size,'sha256':hashlib.sha256(z.read(n)).hexdigest()} for n in z.namelist()}
originals={'manifest.json','results.jsonl','summary.json','compile_commands.json','config.yaml'}|{n for n in expected if n.startswith('logs/')}
windows=os.name=='nt';host='windows' if windows else 'linux'
selected=[(base/'completed','originals'),(base/'receipt-input','stage')] if windows else [(Path('/tmp/rgn-native-lint-20261025-eqncuoh7'),'originals')]
receipt=report/('retirement-'+host+'.json');assert not receipt.exists();records=[]
def linked(p):return p.is_symlink() or getattr(p,'is_junction',lambda:False)()
def bounded(p):
 bound=(root/'build').resolve() if windows else Path('/tmp');absolute=p.resolve(strict=True)
 assert absolute.is_relative_to(bound) and absolute!=bound and not linked(p)
 if not windows:assert p==Path('/tmp/rgn-native-lint-20261025-eqncuoh7')
 return absolute
for folder,kind in selected:
 bounded(folder);rows=[]
 for directory,dirs,names in os.walk(folder,followlinks=False):
  for n in dirs+names:assert not linked(Path(directory)/n)
  for n in names:
   p=Path(directory)/n;name=p.relative_to(folder).as_posix();s=p.stat()
   with p.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
   assert name in expected and (s.st_size,digest)==(expected[name]['bytes'],expected[name]['sha256'])
   rows.append({'name':name,'bytes':s.st_size,'sha256':digest,'mtime_ns':s.st_mtime_ns})
 assert {r['name'] for r in rows}==(originals if kind=='originals' else set(expected))
 ordered=[{k:r[k] for k in ['name','bytes','sha256']} for r in sorted(rows,key=lambda r:r['name'])]
 records.append({'folder':str(folder),'kind':kind,'files':len(rows),'bytes':sum(r['bytes'] for r in rows),'inventory_sha256':hashlib.sha256(json.dumps(ordered,sort_keys=True,separators=(',',':')).encode()).hexdigest(),'rows':rows})
for record in records:
 folder=Path(record['folder']);bounded(folder)
 for row in record['rows']:
  p=folder/row['name'];s=p.stat();assert not linked(p) and (s.st_size,s.st_mtime_ns)==(row['bytes'],row['mtime_ns'])
 shutil.rmtree(folder);record['removed']=not folder.exists();record.pop('rows')
result={'scope':host+' logical bytes only;no NTFS allocation or WSL VHD contraction inferred','evidence_sha256':q['evidence_sha256'],'directories':records,'removed_bytes':sum(r['bytes'] for r in records),'removed_files':sum(r['files'] for r in records)}
receipt.write_bytes((json.dumps(result,indent=2)+'\n').encode());print(json.dumps(result))
