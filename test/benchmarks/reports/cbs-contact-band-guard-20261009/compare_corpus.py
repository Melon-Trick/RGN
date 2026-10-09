from pathlib import Path
import csv
import json
import subprocess
import sys

root=Path.cwd();folder=root/'build/cbs-contact-band-guard-20261009'
binary=root/'build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe'
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics
results=[]
for mode in ('configured','ees'):
 target=folder/(mode+'.csv');args=[str(binary),str(target)]
 if mode=='ees':args.append('--ees')
 run=subprocess.run(args,capture_output=True,text=True,check=True)
 (folder/(mode+'-corpus.log')).write_text(run.stdout+run.stderr)
 with (root/'test/benchmarks/reports/cbs-closed-departure-20261009'/ (mode+'.csv')).open() as stream:before=list(csv.DictReader(stream))
 with target.open() as stream:after=list(csv.DictReader(stream))
 assert len(before)==len(after)==3456
 checked=0
 for expected,actual in zip(before,after,strict=True):
  checked+=compare_metrics(expected,actual,{'timing_pattern':'$^','resource_pattern':'^(minimal_work|optimized_work)$'})
 decreases={name:sum(int(a[name])<int(b[name]) for a,b in zip(after,before,strict=True)) for name in ('minimal_work','optimized_work')}
 results.append({'mode':mode,'rows':len(after),'checked':checked,'decreases':decreases,
                 'all_non_work_values_exact':True,'before_work':sum(int(r['optimized_work']) for r in before),
                 'after_work':sum(int(r['optimized_work']) for r in after)})
(folder/'corpus-receipt.json').write_text(json.dumps({'passed':True,'results':results,'CPU_qualification':False},indent=2)+'\n')
print(results)
