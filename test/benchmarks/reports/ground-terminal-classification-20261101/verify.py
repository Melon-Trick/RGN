from pathlib import Path
import hashlib,json,lzma,tarfile
root=Path(__file__).resolve().parents[4];owner=Path(__file__).resolve().parent;result=[]
for name in ['driven-discrete-preview-20261101','ground-preview-admission-20261101']:
 report=root/'test/benchmarks/reports'/name;index=json.loads((report/'archive.json').read_text())['files']
 with tarfile.open(report/'evidence.tar.xz','r:xz') as stream:
  def read(key):
   packed=key not in index;item=index[key+'.xz' if packed else key];raw=stream.extractfile(item['member']).read();assert len(raw)==item['bytes'] and hashlib.sha256(raw).hexdigest()==item['sha256'];return lzma.decompress(raw) if packed else raw
  for platform in ['windows','linux']:
   rows=json.loads(read('verified-journeys-'+platform+'/results.json'));failures=[]
   for row in rows:
    if row['returncode']==0:continue
    key='verified-journeys-'+platform+'/'+row['case']+'.log';raw=read(key);lines=raw.decode().replace('\r','').splitlines()
    terminal=[l for l in lines if l.startswith(('ground_journey_terminal_refusal ','ground_journey_terminal_horizon '))]
    driven=[l for l in lines if l.startswith('ground_attempt_refusal ')]
    assert bool(terminal)!=bool(driven),(name,platform,row['case'])
    facts=terminal or driven;start=max((i for i,l in enumerate(lines) if l.startswith('ground_journey_terminal_source ')),default=-1) if terminal else -1
    families=[l for l in lines[start+1:] if l.startswith('ground_journey_terminal_family ')] if terminal else []
    failures.append({'case':row['case'],'stage':'terminalPreparation' if terminal else 'drivenMovement','source':lines[start] if start>=0 else None,'refusal':facts[-1],'families':families,'report':'test/benchmarks/reports/'+name,'key':key,'log_sha256':hashlib.sha256(raw).hexdigest()})
   result.append({'report':name,'platform':platform,'round_trips':sum(r['returncode']==0 for r in rows),'failures':failures})
assert json.loads((owner/'classification.json').read_text()) == result, 'classification differs from retained logs'
for row in result:print(row['report'],row['platform'],[(f['case'],f['stage']) for f in row['failures']])
