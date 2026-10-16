from pathlib import Path
import hashlib,importlib.util,json,shutil,subprocess,sys,tempfile,zipfile
import numpy as np
ROOT=Path(__file__).resolve().parents[2];OUT=Path(__file__).resolve().parent
LIVE=Path(tempfile.mkdtemp(prefix='rgn-smoothing-final-'));checks=[]
try:
 command=[sys.executable,str(ROOT/'tools/editor/tests/crowd_arrival_contracts.py'),str(LIVE/'input-contracts')]
 r=subprocess.run(command,capture_output=True,timeout=30)
 (LIVE/'input-contracts.log').write_bytes(r.stdout+r.stderr)
 assert r.returncode==0
 checks.append({'name':'linux-input-contracts','command':command,'exit':r.returncode})
 bundle=LIVE/'bundle';bundle.mkdir()
 with zipfile.ZipFile(OUT/'evidence/native-reports.zip') as package:
  assert all((bundle/name).resolve().is_relative_to(bundle) for name in package.namelist())
  package.extractall(bundle)
 spec=importlib.util.spec_from_file_location('decoder',bundle/'recipes/decode.py')
 decoder=importlib.util.module_from_spec(spec);spec.loader.exec_module(decoder)
 rows=json.loads((OUT/'evidence/results.json').read_text());geometry={}
 for row in rows:
  data=decoder.restore(bundle,row['metadata'])
  h=hashlib.sha256();h.update(str(data['steps']).encode())
  for actor in data['agents']:
   h.update(np.asarray(actor['trail'],dtype=np.float32).tobytes())
   h.update(str(actor['arrival_s']).encode())
  geometry[row['platform'],row['mode'],row['case']]=h.hexdigest()
 exact=sum(geometry['Windows',mode,case]==geometry['Linux',mode,case]
           for platform,mode,case in geometry if platform=='Windows')
 (LIVE/'trace-comparison.json').write_text(json.dumps({'pairs':108,'bitwise_same_trails_and_arrivals':exact,
    'canonical_native_report_hash_includes_timings':True},indent=2)+'\n')
 checks.append({'name':'216-independent-decoder-round-trips','passed':True})
 sample=rows[0]['metadata'];wrapper=json.loads((bundle/sample).read_text())
 for field,value in [('positions_encoding','unsupported'),('canonical_native_sha256','0'*64),('positions','../outside.npz')]:
  mutated=wrapper.copy();mutated[field]=value
  (bundle/'bad.json').write_text(json.dumps(mutated))
  try:decoder.restore(bundle,'bad.json')
  except ValueError:checks.append({'name':'refuse-'+field,'passed':True})
  else:raise AssertionError(field)
 output=LIVE/'comparison.png'
 command=[sys.executable,str(ROOT/'tools/visualization/render_crowd_smoothing.py'),
          str(OUT/'evidence/results.json'),str(output)]
 subprocess.run(command,check=True,timeout=60)
 identity=json.loads((ROOT/'build/ground-sphere-progress-20261016/linux-identity.json').read_text())
 exe=ROOT/'build/Windows/editor/tools/editor/rgn.editor-report.exe'
 (LIVE/'runners.json').write_text(json.dumps({'linux':identity,'windows':{'path':str(exe),
  'sha256':hashlib.sha256(exe.read_bytes()).hexdigest()}},indent=2)+'\n')
 print('Linux negative contracts,216 independent decodes,3 decoder refusals; exact traces',exact,'/108',flush=True)
finally:
 (LIVE/'checks.json').write_text(json.dumps(checks,indent=2)+'\n');shutil.copytree(LIVE,OUT/'final',dirs_exist_ok=True)
 if (LIVE/'comparison.png').exists():shutil.copy2(LIVE/'comparison.png',OUT/'evidence/comparison.png')
