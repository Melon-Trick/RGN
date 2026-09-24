from pathlib import Path
import sys,re,json
sys.path.insert(0,str(Path('tools/test').resolve()))
from regression.core import Report,digest
from regression.policy import load_policy,policy_digest
from regression.timing import assess,measurement_order,environment
out=Path('build/formation-parallel/timings');policy=load_policy(Path('tools/test/regression/profiles/native-common.json'))
r=Report(out,purpose='bounded-parallel-fine-formation',timing_environment=environment())
commands={role:[str(Path(exe).resolve()),str((out/(role+'.csv')).resolve())] for role,exe in {'reference':'build/formation-parallel/reference-group.exe','candidate':'build/Windows/native-dev/native/tests/beyond-the-stars.group-navigation.exe'}.items()}
r.data.update(commands=commands,binaries_sha256={k:digest(Path(v[0])) for k,v in commands.items()},policy={'effective':policy,'sha256':policy_digest(policy)})
elapsed={k:[] for k in ('reference','candidate','reference_control')};samples={k:[] for k in elapsed}
pattern=re.compile(r'formation_group fine=([01]) reverse=([01]) agents=(\d+) steps=(\d+) admission_ms=([\d.]+)')
def run(phase,roles,record):
 functional={}
 for role in roles:
  command=commands['reference' if role=='reference_control' else role]
  text=r.run(phase+'-'+role,command,policy['timeouts']['benchmark'])
  found=pattern.findall(text);assert len(found)==8,(role,text)
  signature=[tuple(int(v) for v in row[:4]) for row in found]
  trace=digest(Path(command[1]));functional[role]=(signature,trace)
  if record:
   elapsed[role].append(r.data['stages'][-1]['elapsed_ms'])
   samples[role].append({'functional':signature,'trace_sha256':trace,'admission_ms':{f'{a}/{b}/{c}':float(e) for a,b,c,d,e in found}})
 assert all(v==functional['reference'] for v in functional.values()),'Functional formation trace changed'
try:
 run('warmup',('reference','candidate'),False)
 for i in range(policy['timing']['rounds']): run(f'pair-{i+1}',measurement_order(i,'reference','candidate','reference_control'),True)
 r.data.update(samples=samples,elapsed_ms=elapsed,timing=assess(elapsed['reference'],elapsed['candidate'],policy['timing'],elapsed['reference_control']))
 print(r.data['timing'],flush=True)
finally:r.save()
