from pathlib import Path
import json
import shutil
import subprocess

root=Path.cwd();out=root/'build/cbs-rank-pruning-20261009'
snapshot=out/'candidate-sources'
candidate=out/'candidate/rgn/motion/control/cbs/conflict_selection/ranked.h'
candidate.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(snapshot/'ranked.h',candidate)
rows=[]
for phase,header in (('red','reference'),('green','candidate')):
    args=['C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe','-std=c++20','-O2','-Wall','-Wextra','-Werror',
          '-I'+str(out/header),'-I'+str(snapshot),'-Inative/include','-Inative/internal','-Inative/tests',
          str(out/'pruning.cpp'),'-o',str(out/(phase+'.exe'))]
    build=subprocess.run(args,capture_output=True);(out/(phase+'-build.log')).write_bytes(build.stdout+build.stderr)
    assert build.returncode==0,build.stderr.decode()
    run=subprocess.run([str(out/(phase+'.exe'))],capture_output=True)
    (out/(phase+'.log')).write_bytes(run.stdout+run.stderr)
    assert run.returncode==(1 if phase=='red' else 0)
    rows.append({'phase':phase,'returncode':run.returncode,'compile':args,'output':(run.stdout+run.stderr).decode()})
(out/'red-green.json').write_text(json.dumps(rows,indent=2)+'\n')
print('Isolated rejected candidate reproduces red/green; production unchanged')
