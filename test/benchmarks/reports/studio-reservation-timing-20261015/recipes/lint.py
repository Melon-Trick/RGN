from pathlib import Path
import hashlib,json,shlex,shutil,subprocess,tempfile
OUT=Path(__file__).resolve().parent;ROOT=OUT.parents[1]
BASE=Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate');BUILD=BASE/'build'
LIVE=Path(tempfile.mkdtemp(prefix='rgn-reservation-timing-lint-'));rows=[]
commands=subprocess.check_output(['ninja','-C',str(BUILD),'-t','commands','rgn.editor-report','rgn.editor-domain-tests','rgn.editor-report-tests'],text=True).splitlines()
files=['tools/editor/src/scene/reservation_settings.cpp','tools/editor/src/scene/document.cpp','tools/editor/src/scene/serialization/scene_decode.cpp','tools/editor/src/scene/serialization/scene_encode.cpp','tools/editor/src/runner_reservations.cpp','tools/editor/src/reporting/report_io.cpp','tools/editor/src/runner_panel.cpp','tools/editor/tests/reservation_timing_tests.cpp','tools/editor/tests/domain_tests.cpp','tools/editor/tests/report_tests.cpp']
try:
 for name in files:
  source={'tools/editor/src/scene/reservation_settings.cpp':'tools/editor/src/scene/document.cpp','tools/editor/src/runner_panel.cpp':'tools/editor/src/scene/document.cpp','tools/editor/tests/reservation_timing_tests.cpp':'tools/editor/tests/domain_tests.cpp'}.get(name,name)
  command=shlex.split(next(c for c in commands if c.endswith(' -c '+str(BASE/'source'/source))));args=[];index=1
  while index<len(command):
   value=command[index].replace(str(BASE/'source/native'),str(ROOT/'native')).replace(str(BASE/'source/tools/editor'),str(ROOT/'tools/editor'))
   if value in ('-o','-MF','-MT','-c'):index+=2;continue
   if value not in ('-MD','-Werror'):args.append(value)
   index+=1
  if name.endswith('runner_panel.cpp'):args+=['-isystem',str(ROOT/'tools/editor/vendor/imgui')]
  args=['clang-tidy-22',str(ROOT/name),'--config-file='+str(ROOT/'.clang-tidy'),'--','-Wno-unknown-warning-option','-I'+str(ROOT/'native/internal'),'-I'+str(ROOT/'native/include'),*args]
  result=subprocess.run(args,cwd=ROOT,capture_output=True,timeout=180);(LIVE/(Path(name).stem+'-tidy.log')).write_bytes(result.stdout+result.stderr)
  rows.append({'source':name,'source_sha256':hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),'command':args,'exit':result.returncode});(LIVE/'results.json').write_text(json.dumps(rows,indent=2)+'\n');print(name,result.returncode,flush=True)
 if any(r['exit'] for r in rows):raise SystemExit(1)
finally:shutil.copytree(LIVE,OUT/'strict-lint'/LIVE.name,dirs_exist_ok=True)
