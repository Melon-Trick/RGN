import json
import shlex
import subprocess
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
BUILD = ROOT / 'build/Windows/editor'
sys.path.insert(0,str(ROOT/'tools/test'))
from regression.core import Report, digest
from regression.timing import measure_benchmark, environment, assess_metric

commands=json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8'))
entry=next(c for c in commands if c['file'].endswith('/report_main.cpp'))
args=shlex.split(entry['command']); compiler=args[0]
args.insert(1,f'-I{ROOT / "native/benchmarks"}')
args[args.index('-c')+1]=str(OUT/'query_probe.cpp')
args[args.index('-o')+1]=str(OUT/'query_probe.obj')
subprocess.run(args,cwd=BUILD,check=True)
subprocess.run([compiler,'-O3','-DNDEBUG','-std=c++20','-c',str(ROOT/'native/benchmarks/allocation_probe.cpp'),'-o',str(OUT/'allocation_probe.obj')],check=True)
block=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in block.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
executables={}
for role in ('reference','candidate'):
    role_libs=[str(OUT/'reference/librgn_native.a') if role=='reference' and name=='native/librgn_native.a' else name for name in libs]
    exe=OUT/f'query-{role}.exe'
    subprocess.run([compiler,'-O3','-DNDEBUG',str(OUT/'query_probe.obj'),str(OUT/'allocation_probe.obj'),'-o',str(exe),*role_libs],cwd=BUILD,check=True)
    executables[role]=exe
timing={'warmups':1,'rounds':8,'maximum_regression_percent':10,'jitter_ms':5,'reference_controls':True}
rules={'timing_pattern':r'(^|_)(ms|us|ns|seconds|time|speed|speedup|ratio|rate)(_|$)','resource_pattern':r'(^|_)(allocations|allocated_bytes|retained_bytes|bytes)$'}
report=Report(OUT/'controlled',reference_sha='93e5384b08cf49115ef9996418e7f86a40ce04d8',environment=environment(),timing_policy=timing,reference_archive_sha256=digest(OUT/'reference/librgn_native.a'),candidate_archive_sha256=digest(BUILD/'native/librgn_native.a'),scope='Two single Volume queries per authored world, full fine graph, same radius/quotas. No CBS timing claim.')
for name in ('flight-shaft','flight-offset-rings'):
    source=ROOT/'tools/editor/examples/campaign'/f'{name}.json'
    assert source.exists(),source
    calls={role:[str(exe),str(source)] for role,exe in executables.items()}
    measured=measure_benchmark(name,calls,timing,rules,report,120)
    measured['internal_timing']=[assess_metric(measured,f'direction_{direction}_query_ms',timing) for direction in (0,1)]
    report.save()
report.data['passed']=all(item['timing']['passed'] and all(m['passed'] for m in item['internal_timing']) for item in report.data['benchmarks'].values())
report.save()
print(json.dumps({name:{'process':item['timing'],'queries':item['internal_timing']} for name,item in report.data['benchmarks'].items()},indent=2),flush=True)
raise SystemExit(0 if report.data['passed'] else 1)
