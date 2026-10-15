from pathlib import Path
import hashlib,json,shutil,zipfile
OUT=Path(__file__).resolve().parent;ROOT=OUT.parents[1];DEST=ROOT/'test/benchmarks/reports/studio-reservation-timing-20261015';DEST.mkdir(parents=True,exist_ok=True)
full=max((OUT/'studio-complete').iterdir(),key=lambda p:p.stat().st_mtime);assert json.loads((full/'regression.json').read_text())['passed']
lint=max((OUT/'strict-lint').iterdir(),key=lambda p:p.stat().st_mtime);assert all(r['exit']==0 for r in json.loads((lint/'results.json').read_text()))
feedback=max((OUT/'development').iterdir(),key=lambda p:p.stat().st_mtime);assert json.loads((feedback/'regression.json').read_text())['passed']
replays=ROOT/'build/Windows/editor/tools/editor/reservation-timing-replays';replay=max(replays.iterdir(),key=lambda p:p.stat().st_mtime);assert all(r['contract_passed'] for r in json.loads((replay/'summary.json').read_text()))
matrix=next(OUT.glob('timing-matrix-*'));manifest=[]
def archive(name,roots):
 target=DEST/(name+'.zip');raw=0;count=0
 with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for prefix,source in roots:
   for p in sorted(source.rglob('*')):
    if not p.is_file() or p.suffix not in ('.json','.log','.xml','.py','.ps1','.cpp','.h','.txt'):continue
    data=p.read_bytes();entry=prefix+'/'+p.relative_to(source).as_posix();z.writestr(entry,data);raw+=len(data);count+=1
 with zipfile.ZipFile(target) as z:
  assert z.testzip() is None
  for info in z.infolist():
   data=z.read(info)
   if info.filename.endswith('.json'):json.loads(data)
 manifest.append({'path':target.name,'sha256':hashlib.sha256(target.read_bytes()).hexdigest(),'files':count,'raw_bytes':raw,'compressed_bytes':target.stat().st_size,'crc_and_json_readback':True})
 print(name,count,round(target.stat().st_size/1048576,2),'MiB',flush=True)
archive('studio-qualification',[('full',full),('final-feedback',feedback),('codec',ROOT/'build/Windows/editor/tools/editor/reservation-timing-contracts'),('timing-replays',replay),('lint',OUT/'strict-lint')])
archive('timing-matrix',[('matrix',matrix)])
archive('rejected-trials',[('trial-sources',OUT/'sources'),('probe',OUT/'probe'),('probe-flow',OUT/'probe-flow')])
recipes=DEST/'recipes';recipes.mkdir(exist_ok=True)
for name in ('development.ps1','studio_complete.ps1','studio-policy.json','timing_matrix.py','timing_matrix.ps1','timing_probe.py','timing_probe.ps1','lint.py','retain.py','source-hashes.json','identity.json','sdk-identities.json','render.py','update_status.py','probe.py','probe_flow.py','build_linux_first.py','build_linux_flow.py'):
 p=OUT/name
 if p.exists():shutil.copy2(p,recipes/name)
for p in (full/'tests.xml',full/'regression.json',feedback/'tests.xml',feedback/'regression.json',lint/'results.json',matrix/'summary.json',replay/'summary.json'):
 name=('studio-'+p.name if p.parent==full else 'feedback-'+p.name if p.parent==feedback else 'lint-'+p.name if p.parent==lint else 'matrix-'+p.name if p.parent==matrix else 'replay-'+p.name);shutil.copy2(p,DEST/name)
(DEST/'artifacts.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
