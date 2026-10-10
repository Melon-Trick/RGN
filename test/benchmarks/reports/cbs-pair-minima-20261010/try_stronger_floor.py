import csv
import hashlib
import json
import shlex
import subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent/'stronger-floor'
OUT.mkdir(exist_ok=True)
BUILD=ROOT/'build/Windows/editor'
PREFIX=Path('rgn/motion/control/cbs/pairs')
changes={
 'earliest_fixed_pair_admission.h':{
 '#include <rgn/motion/control/cbs/search/contract.h>':'#include <rgn/motion/control/cbs/search/contract.h>\n#include <cmath>',
 'return {{ceiling, false}, options};':'return {{std::isfinite(base) ? base : ceiling, false}, options};'},
 'nearest_radial_pair_escape.h':{
 'return {{ceiling, false}, radius};':'return {{std::isfinite(std::min(firstCost, secondCost)) ? std::min(firstCost, secondCost) : ceiling, false}, radius};'}}
for name,patches in changes.items():
 text=(ROOT/'native/internal'/PREFIX/name).read_text(encoding='utf-8')
 for before,after in patches.items():
  assert text.count(before)==1,(name,before)
  text=text.replace(before,after)
 target=OUT/'include'/PREFIX/name;target.parent.mkdir(parents=True,exist_ok=True)
 target.write_text(text,encoding='utf-8',newline='\n')
entries=json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8'))
entry=next(e for e in entries if e['file'].endswith('/cbs_minimal_composition_tests.cpp'))
compile=shlex.split(entry['command']);compiler=compile[0]
compile.insert(1,'-I'+str(OUT/'include'))
obj=OUT/'corpus.obj';compile[compile.index('-o')+1]=str(obj)
compile[compile.index('-c')+1]=str(ROOT/'native/tests/cbs_minimal_composition_tests.cpp')
with (OUT/'compile.log').open('w',encoding='utf-8') as log: subprocess.run(compile,cwd=BUILD,stdout=log,stderr=subprocess.STDOUT,check=True)
block=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in block.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
exe=OUT/'corpus.exe';subprocess.run([compiler,'-O3','-DNDEBUG',str(obj),'-o',str(exe),*libs],cwd=BUILD,check=True)
roles={'reference':BUILD/'native/tests/rgn.cbs-minimal-composition.exe','candidate':exe}
rows={}
for role,binary in roles.items():
 with (OUT/(role+'.log')).open('w',encoding='utf-8') as log: subprocess.run([str(binary),str(OUT/(role+'.csv'))],stdout=log,stderr=subprocess.STDOUT,check=True)
 with (OUT/(role+'.csv')).open(encoding='utf-8') as stream: rows[role]=list(csv.DictReader(stream))
 assert len(rows[role])==3456
failures=[];changes=[]
resources=('minimal_work','minimal_nodes','minimal_peak','optimized_work','optimized_nodes','optimized_peak')
for before,after in zip(rows['reference'],rows['candidate'],strict=True):
 assert {k:v for k,v in before.items() if k not in resources}=={k:v for k,v in after.items() if k not in resources}
 increases={k:[int(before[k]),int(after[k])] for k in resources if int(after[k])>int(before[k])}
 if increases: failures.append({'trial':before['trial'],'routes':before['routes'],'variant':before['variant'],'factor':before['factor'],'increases':increases})
 if before!=after: changes.append({'trial':before['trial'],'routes':before['routes'],'variant':before['variant'],'factor':before['factor'],'deltas':{k:int(after[k])-int(before[k]) for k in resources}})
result={'passed':not failures,'cases':3456,'functional_fields_equal':True,'changes':changes,'failures':failures,
 'private_candidate_only':True,'reference_head':subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),
 'sources':{str(p.relative_to(OUT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in (OUT/'include').rglob('*.h')}}
(OUT/'regression.json').write_text(json.dumps(result,indent=2),encoding='utf-8',newline='\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('changes','failures','sources')})+' changed='+str(len(changes))+' failures='+str(len(failures)),flush=True)
raise SystemExit(0 if result['passed'] else 1)
