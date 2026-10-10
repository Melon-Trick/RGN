import hashlib
import json
import shlex
import shutil
import subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
DEST=OUT/'stronger-floor'
BUILD=ROOT/'build/Windows/editor'
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
entry=next(e for e in json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8')) if e['file'].endswith('/navigation_cbs_reservations.cpp'))
args=shlex.split(entry['command']);compiler=args[0]
args.insert(1,'-I'+str(OUT/'include'));args.insert(1,'-I'+str(DEST/'include'))
obj=DEST/'navigation_cbs_reservations.cpp.obj'
args[args.index('-o')+1]=str(obj);args[args.index('-c')+1]=str(OUT/'navigation_cbs_reservations.cpp')
archive=BUILD/'native/librgn_native.a';runner=BUILD/'tools/editor/rgn.editor-report.exe'
before={str(p.relative_to(ROOT)):digest(p) for p in (archive,runner)}
with (DEST/'studio-compile.log').open('w',encoding='utf-8') as log:subprocess.run(args,cwd=BUILD,stdout=log,stderr=subprocess.STDOUT,check=True)
trial=DEST/'librgn_native.a';shutil.copyfile(archive,trial)
subprocess.run([str(Path(compiler).with_name('ar.exe')),'r',str(trial),str(obj)],check=True)
block=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in block.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
libs=[str(trial) if s=='native/librgn_native.a' else s for s in libs]
exe=DEST/'rgn.editor-report.exe'
subprocess.run([compiler,'-O3','-DNDEBUG','tools/editor/CMakeFiles/rgn.editor-report.dir/src/report_main.cpp.obj','-o',str(exe),*libs],cwd=BUILD,check=True)
shutil.copyfile(BUILD/'tools/editor/libwinpthread-1.dll',DEST/'libwinpthread-1.dll')
assert before=={str(p.relative_to(ROOT)):digest(p) for p in (archive,runner)}
(DEST/'studio-inputs.json').write_text(json.dumps({'reference_head':subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),
 'production_before_after':before,'private_runner_sha256':digest(exe),'compile_command':args,
 'changed_archive_objects':1,'CPU_qualification':False},indent=2),encoding='utf-8')
print('Stronger-floor single-object private Studio probe built',flush=True)
