from pathlib import Path
import sys,json
sys.path.insert(0,str(Path('tools/test').resolve()))
from regression.core import Report,parse_metrics,compare_metrics,digest
from regression.policy import load_policy,policy_digest
from regression.timing import assess,measurement_order,environment
p=load_policy(Path('tools/test/regression/profiles/native-common.json'))
r=Report('build/formation-cost/pipeline-reviewed',purpose='explicit-geometric-cost-review',timing_environment=environment())
commands={v:[str(Path(f'build/Windows/{b}/native/benchmarks/beyond-the-stars.navigation-pipeline-benchmark.exe').resolve())] for v,b in [('reference','congestion-reference'),('candidate','native-dev')]}
review={'processed_points':('21','28'),'processed_length':('74.08','74.31'),'corridor_samples':('80','79'),'accepted_smooth_segments':('2','3'),'short_repair_nodes':('165','123'),'short_full_replan_nodes':('513','16')}
r.data.update(reviewed_metrics=review,policy={'effective':p,'sha256':policy_digest(p)},commands=commands,binaries_sha256={v:digest(Path(c[0])) for v,c in commands.items()})
elapsed={v:[] for v in ('reference','candidate','reference_control')}; samples={v:[] for v in elapsed}
def run(phase,roles,record):
 values={}
 for role in roles:
  command=commands['reference' if role=='reference_control' else role]
  values[role]=parse_metrics(r.run(phase+'-'+role,command,p['timeouts']['benchmark']),p['metrics'])
  if record: elapsed[role].append(r.data['stages'][-1]['elapsed_ms']); samples[role].append(values[role])
 for role,metrics in values.items():
  for key,expected in review.items():
   if metrics[key]!=expected[role=='candidate']: raise ValueError(f'Unreviewed metric {role}:{key}={metrics[key]}')
 compare_metrics({k:v for k,v in values['reference'].items() if k not in review},{k:v for k,v in values['candidate'].items() if k not in review},p['metrics'])
try:
 run('warmup',('reference','candidate'),False)
 for i in range(p['timing']['rounds']): run(f'pair-{i+1}',measurement_order(i,'reference','candidate','reference_control'),True)
 r.data.update(elapsed_ms=elapsed,samples=samples,timing=assess(elapsed['reference'],elapsed['candidate'],p['timing'],elapsed['reference_control']))
 r.data['reviewed_diagnostic_passed']=r.data['timing']['passed']
finally: r.save()
