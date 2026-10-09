from pathlib import Path
import json, subprocess, os, sys
root=Path.cwd();folder=root/'build/cbs-ees-removal-20261009'
policy=json.loads((root/'tools/test/development.json').read_text())
scale=set(policy['scopes']['cbs-scale']['tests']);bounds=policy['scopes']['cbs-bounds']
policy['scopes']['cbs-complement']={**bounds,'tests':[t for t in bounds['tests'] if t not in scale]}
policy['scopes']['cbs-bounded-maps']['targets'].append('rgn.editor')
policy['scopes']['retirement-guard']={'targets':['rgn.cbs-domain-composition'],'tests':['motion-control-packages'],'java':False,'python':False}
(folder/'feedback-policy.json').write_text(json.dumps(policy,indent=2)+'\n')
common=[sys.executable,'tools/test/development.py','--build','build/Windows/editor','--jobs','2',
        '--cmake','C:/Program Files/CMake/bin/cmake.exe','--ctest','C:/Program Files/CMake/bin/ctest.exe',
        '--policy',str(folder/'feedback-policy.json')]
for scope in ('cbs-scale','cbs-complement','bindings','cbs-bounded-maps','retirement-guard'):
    args=common+['--scope',scope,'--output',str(folder/scope)]
    # Java compilation/nativeTest/publication already ran in coordination; bindings reuses Gradle outputs.
    if scope=='bindings':args.append('--publication')
    subprocess.run(args,check=True,env=os.environ)
