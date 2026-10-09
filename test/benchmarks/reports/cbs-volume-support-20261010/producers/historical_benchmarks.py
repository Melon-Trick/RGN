import json
import re
import shlex
import subprocess
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
BUILD=ROOT/'build/Windows/editor'
DEST=OUT/'historical-benchmarks'
DEST.mkdir(exist_ok=True)
sys.path.insert(0,str(ROOT/'tools/test'))
from regression.core import Report,digest
from regression.timing import measure_benchmark,environment

entries=json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8'))
entry=next(row for row in entries if row['file'].endswith('/volume_query_tests.cpp'))
template=shlex.split(entry['command']); compiler=template[0]
ninja=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in ninja.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
sources=re.findall(r'rgn_add_native_benchmark\((\S+) (\S+)\)',(ROOT/'native/benchmarks/CMakeLists.txt').read_text(encoding='utf-8'))
executables={}
for name,source in sources:
    obj=DEST/f'{name}.obj'
    args=template.copy(); args[args.index('-o')+1]=str(obj); args[args.index('-c')+1]=str(ROOT/'native/benchmarks'/source)
    subprocess.run(args,cwd=BUILD,check=True)
    extra=[str(OUT/'allocation_probe.obj')] if name in ('snapshot-cow','multi-domain','path-following','volume-query') else []
    executables[name]={}
    for role in ('reference','candidate'):
        role_libs=[str(OUT/'reference/librgn_native.a') if role=='reference' and item=='native/librgn_native.a' else item for item in libs]
        exe=DEST/f'{name}-{role}.exe'
        subprocess.run([compiler,'-O3','-DNDEBUG',str(obj),*extra,'-o',str(exe),*role_libs],cwd=BUILD,check=True)
        executables[name][role]=exe
policy=json.loads((ROOT/'tools/test/regression/profiles/native-common.json').read_text(encoding='utf-8'))
report=Report(DEST/'measurements',reference_sha='93e5384b08cf49115ef9996418e7f86a40ce04d8',environment=environment(),compiler_command=template,reference_archive_sha256=digest(OUT/'reference/librgn_native.a'),candidate_archive_sha256=digest(BUILD/'native/librgn_native.a'),scope='Historical owned benchmark sources recompiled with identical Release flags; preserved baseline files. Incremental archive comparison, not a full native campaign.')
failures=[]
for name,roles in executables.items():
    base=ROOT/'test/benchmarks/baselines/native'/f'{name}.txt'
    report.data.setdefault('sources',{})[name]={'source_sha256':digest(ROOT/'native/benchmarks'/dict(sources)[name]),'baseline_sha256':digest(base)}
    calls={role:[str(exe)] for role,exe in roles.items()}
    for role,exe in roles.items():
        try:
            report.run(f'absolute-{name}-{role}',['C:/Program Files/CMake/bin/cmake.exe',f'-DRGN_BENCHMARK_EXECUTABLE={exe}',f'-DRGN_BENCHMARK_BASELINE={base}','-P',str(ROOT/'native/benchmarks/run_benchmark_contract.cmake')],180)
        except (RuntimeError,subprocess.TimeoutExpired) as error:
            failures.append({'name':name,'role':role,'phase':'absolute','error':str(error)})
            report.data['failures']=failures;report.save()
    try:
        measure_benchmark(name,calls,policy['timing'],policy['metrics'],report,180)
    except (RuntimeError,ValueError,subprocess.TimeoutExpired) as error:
        failures.append({'name':name,'phase':'comparison','error':str(error)})
        report.data['failures']=failures;report.save()
roles=executables['multi-domain']; calls={role:[str(exe),'--link-publication'] for role,exe in roles.items()}
measure_benchmark('link-publication',calls,policy['timing'],policy['metrics'],report,180)
report.data['passed']=not failures and all(item.get('timing',{}).get('passed',False) for item in report.data['benchmarks'].values())
report.save()
print(json.dumps({name:{k:v for k,v in item.get('timing',{}).items() if k in ('verdict','reference_median_ms','candidate_median_ms')} for name,item in report.data['benchmarks'].items()}),flush=True)
raise SystemExit(0 if report.data['passed'] else 1)
