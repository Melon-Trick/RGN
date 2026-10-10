import hashlib
import json
import subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
compiler='C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe'
args=[compiler,'-std=c++20','-O2','-Wall','-Wextra','-Wpedantic','-Wconversion','-Wshadow','-Werror',
 '-I'+str(OUT/'include'),'-I'+str(ROOT/'native/internal'),'-I'+str(ROOT/'native/include'),
 str(OUT/'observer_tests.cpp'),'-o',str(OUT/'observer-tests.exe')]
with (OUT/'observer-compile.log').open('w',encoding='utf-8') as log: subprocess.run(args,stdout=log,stderr=subprocess.STDOUT,check=True)
run=subprocess.run([str(OUT/'observer-tests.exe')],capture_output=True,text=True,encoding='utf-8')
(OUT/'observer-run.log').write_text(run.stdout+run.stderr,encoding='utf-8')
assert run.returncode==0,run.stderr
header=OUT/'include/rgn/motion/control/cbs/minimum_profile.h'
before=header.read_text(encoding='utf-8')
target=OUT/'mutation/rgn/motion/control/cbs/minimum_profile.h';target.parent.mkdir(parents=True,exist_ok=True)
target.write_text(before.replace('++ledger.work[ledger.phase][ledger.service];',''),encoding='utf-8')
mutated=args.copy();mutated.insert(1,'-I'+str(OUT/'mutation'));mutated[-1]=str(OUT/'observer-mutation.exe')
subprocess.run(mutated,check=True)
bad=subprocess.run([mutated[-1]],capture_output=True,text=True,encoding='utf-8')
(OUT/'observer-mutation.log').write_text(bad.stdout+bad.stderr,encoding='utf-8')
assert bad.returncode==1 and 'work' in bad.stderr,bad.stderr
(OUT/'observer-receipt.json').write_text(json.dumps({'passed':True,'categories':4,'cases':7,
 'observer_header_sha256':hashlib.sha256(header.read_bytes()).hexdigest(),'mutation_refused':True,
 'kind':'Private observation guards; no progress or performance claim'},indent=2),encoding='utf-8')
print(run.stdout,flush=True)
