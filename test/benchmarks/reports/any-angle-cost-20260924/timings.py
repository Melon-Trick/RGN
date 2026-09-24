from pathlib import Path
import sys,json
sys.path.insert(0,str(Path('tools/test').resolve()))
from regression.cmake import manifest
from regression.core import Report, digest
from regression.policy import load_policy, policy_digest
from regression.timing import environment, measure_benchmark
policy=load_policy(Path('tools/test/regression/profiles/native-common.json'))
report=Report('build/formation-cost/timings',purpose='all-historical-benchmarks-after-geometric-cost-fix',timing_environment=environment())
manifests={role:manifest(Path(build).resolve(),policy['build']) for role,build in {'reference':'build/Windows/congestion-reference','candidate':'build/Windows/native-dev'}.items()}
names=sorted(manifests['reference']); assert names==sorted(manifests['candidate'])
report.data['policy']={'sha256':policy_digest(policy),'effective':policy}
report.data['commands']=manifests
report.data['binaries_sha256']={r:{n:digest(Path(m[n][0])) for n in names} for r,m in manifests.items()}
report.data['failures']={}
try:
 for name in names:
  try:
   entry=measure_benchmark(name,{role:items[name] for role,items in manifests.items()},policy['timing'],policy['metrics'],report,policy['timeouts']['benchmark'])
   print(name,entry['timing']['verdict'],flush=True)
  except (ValueError,RuntimeError) as e:
   report.data['failures'][name]=str(e); print(name,str(e),flush=True);report.save()
 report.data['diagnostic_passed']=not report.data['failures'] and all(x.get('timing',{}).get('passed',False) for x in report.data['benchmarks'].values())
finally: report.save()
