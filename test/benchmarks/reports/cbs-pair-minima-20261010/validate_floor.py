import json
import subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
compiler='C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe'
rows=[]
for role in ('reference','candidate'):
 args=[compiler,'-std=c++20','-O2','-Wall','-Wextra','-Wpedantic','-Wconversion','-Wshadow','-Werror']
 if role=='candidate':args+=['-I'+str(OUT/'stronger-floor/include')]
 args+=['-I'+str(ROOT/'native/internal'),'-I'+str(ROOT/'native/include'),str(OUT/'stronger_floor_tests.cpp'),'-o',str(OUT/(role+'-floor-tests.exe'))]
 with (OUT/(role+'-floor-build.log')).open('w',encoding='utf-8') as log: subprocess.run(args,stdout=log,stderr=subprocess.STDOUT,check=True)
 run=subprocess.run([args[-1]],capture_output=True,text=True,encoding='utf-8')
 (OUT/(role+'-floor-run.log')).write_text(run.stdout+run.stderr,encoding='utf-8')
 assert run.returncode==(1 if role=='reference' else 0),run
 rows.append({'role':role,'exit_code':run.returncode,'output':run.stdout+run.stderr})
(OUT/'floor-red-green.json').write_text(json.dumps({'passed':True,'rows':rows},indent=2),encoding='utf-8')
print(rows,flush=True)
