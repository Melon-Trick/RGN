from pathlib import Path
import json, shlex, subprocess
root=Path.cwd();folder=root/'build/cbs-ees-removal-20261009';build=root/'build/Windows/editor'
reference='269d7c3c0db8fc36c3112ca6813b517a0ee78e0c'
for path in ('native/include/rgn/native_api.h','native/include/rgn/motion/control/navigation_reservation_cbs_search.h'):
    target=folder/'reference'/Path(path).relative_to('native/include');target.parent.mkdir(parents=True,exist_ok=True)
    target.write_bytes(subprocess.check_output(['git','show',reference+':'+path]))
entry=next(c for c in json.loads((build/'compile_commands.json').read_text()) if c['file'].endswith('c_api_cbs_search_defaults_tests.cpp'))
for mode in ('red','green'):
    args=[s.strip('"') for s in shlex.split(entry['command'],posix=False)]
    if mode=='red':args.insert(2,'-I'+str(folder/'reference'))
    args[args.index('-o')+1]=str(folder/(mode+'.exe'));args.remove('-c')
    with (folder/(mode+'-compile.log')).open('w') as log:
        compiled=subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT)
    assert compiled.returncode==0,(mode,compiled.returncode)
    run=subprocess.run([str(folder/(mode+'.exe'))],capture_output=True)
    (folder/(mode+'-run.log')).write_bytes(run.stdout+run.stderr)
    assert run.returncode==(1 if mode=='red' else 0),(mode,run.returncode)
    print(mode,'exit',run.returncode)
