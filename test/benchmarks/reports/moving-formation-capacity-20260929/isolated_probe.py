from pathlib import Path
import json,shlex,subprocess,os
root=Path.cwd();build=root/'build/Windows/native-dev';out=root/'build/plan-team/formation-groups/final-validation';out.mkdir(exist_ok=True)
entries=json.loads((build/'compile_commands.json').read_text());records=[];objects={}
files=['native/src/motion/control/navigation_moving_formation.cpp','native/tests/moving_formation_extent_tests.cpp','tools/editor/tests/moving_formation_corpus_tests.cpp','tools/editor/tests/moving_formation_groups_tests.cpp','tools/editor/tests/moving_formation_third_tests.cpp']
for source in files:
 template=source if source.startswith('native/src') else 'native/tests/moving_formation_tests.cpp' if source.startswith('native') else 'tools/editor/tests/moving_formation_tests.cpp'
 entry=next(e for e in entries if e['file'].replace('\\','/').endswith('/'+template));args=shlex.split(entry['command'],posix=False);obj=out/(Path(source).stem+'.obj');args[args.index('-c')+1]=str(root/source);args[args.index('-o')+1]=str(obj);args.insert(1,'-I'+str(root/'native/internal'))
 records.append({'directory':str(build),'file':str(root/source),'arguments':args});objects[source]=obj
 p=subprocess.run(args,cwd=build,capture_output=True,text=True);(out/(Path(source).stem+'-build.log')).write_text(p.stdout+p.stderr);print(source,p.returncode,flush=True)
 if p.returncode:print(p.stdout+p.stderr);raise SystemExit(p.returncode)
(out/'compile_commands.json').write_text(json.dumps(records))
os.environ['PATH']=str(Path(args[0]).parent)+os.pathsep+os.environ['PATH']
for source in files[1:]:
 name=Path(source).stem;case=out/name;case.mkdir(exist_ok=True);exe=case/(name+'.exe')
 libs=['tools/editor/libbts_editor_model.a'] if source.startswith('tools') else []
 libs+=['native/libbeyond_the_stars_native.a','-lpthread']
 if source.startswith('tools'):libs+=['dependencies/jolt/libJolt.a','-lkernel32','-luser32','-lgdi32','-lwinspool','-lshell32','-lole32','-loleaut32','-luuid','-lcomdlg32','-ladvapi32']
 p=subprocess.run([args[0],str(objects[source]),str(objects[files[0]]),'-o',str(exe),*libs],cwd=build,capture_output=True,text=True);(case/'link.log').write_text(p.stdout+p.stderr);p.check_returncode()
 command=[str(exe)]
 if source.startswith('tools'):command += [str(root/'test/fixtures/recast-v1.6.0/dungeon.obj'),str(case)]
 with (case/'run.log').open('w') as log:p=subprocess.run(command,stdout=log,stderr=log,timeout=240)
 print(name,p.returncode,(case/'run.log').read_text()[-5000:],flush=True)
 if p.returncode:raise SystemExit(p.returncode)
