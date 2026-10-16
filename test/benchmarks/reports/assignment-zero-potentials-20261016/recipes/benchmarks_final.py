"""Historical contracts and controlled timing via the native regression framework."""
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[1]
sys.path.insert(0,str(ROOT/'tools/test'))
from regression.core import Report,digest
from regression.policy import load_policy
from regression.timing import environment,measure_benchmark
identity=json.loads((OUT/'bench-runners.json').read_text())
assert len(identity['binaries'])==21
policy=load_policy(ROOT/'tools/test/regression/profiles/native-common.json')
LIVE=Path(tempfile.mkdtemp(prefix='rgn-old-bench-campaign-'))
class QuietReport(Report):
    def run(self,*args,**kwargs):
        with contextlib.redirect_stdout(io.StringIO()):
            return super().run(*args,**kwargs)
report=QuietReport(LIVE,scope='21 historical contracts and controlled benchmark timing; not full native-all',
                   environment=environment(),policy=policy,runners=identity)
cpu=min(os.sched_getaffinity(0))
try:
    report.data['contracts']={}
    for name,roles in identity['binaries'].items():
        candidate=roles['candidate'];executable=Path(candidate['path'])
        assert digest(executable)==candidate['sha256']
        if name=='link-publication':
            command=['taskset','-c',str(cpu),str(executable),*candidate['arguments']]
        else:
            command=['cmake','-DRGN_BENCHMARK_EXECUTABLE='+str(executable),
                     '-DRGN_BENCHMARK_BASELINE='+str(ROOT/'test/benchmarks/baselines/native'/f'{name}.txt'),
                     '-P',str(ROOT/'native/benchmarks/run_benchmark_contract.cmake')]
        report.run('contract-'+name,command,policy['timeouts']['benchmark'])
        report.data['contracts'][name]=True;report.save()
        shutil.copytree(LIVE,OUT/'non-cbs-benchmarks',dirs_exist_ok=True)
        print('contract',name,'pass',flush=True)
    measured=[]
    for name,roles in identity['binaries'].items():
        commands={}
        for role,v in roles.items():
            assert digest(Path(v['path']))==v['sha256']
            commands[role]=['taskset','-c',str(cpu),v['path'],*v['arguments']]
        entry=measure_benchmark(name,commands,policy['timing'],policy['metrics'],report,
                                policy['timeouts']['benchmark'])
        shutil.copytree(LIVE,OUT/'non-cbs-benchmarks',dirs_exist_ok=True)
        print('timing',name,entry['timing']['verdict'],
              round(entry['timing']['reference_median_ms'],3),
              round(entry['timing']['candidate_median_ms'],3),'ms',flush=True)
        measured.append(entry['timing'])
    report.data['passed']=all(v['passed'] for v in measured)
finally:
    report.save()
    shutil.copytree(LIVE,OUT/'non-cbs-benchmarks',dirs_exist_ok=True)
print('controlled timing:',sum(v['passed'] for v in measured),'/',len(measured),'pass; all original verdicts retained',flush=True)
