from pathlib import Path
import hashlib
import json
import shlex
import subprocess

root=Path.cwd();folder=root/'build/cbs-refinement-ablation-20261009'
out=folder/'cache-counterexamples';out.mkdir(exist_ok=True)
include=out/'include/rgn/motion/control/cbs/conflict_selection';include.mkdir(parents=True,exist_ok=True)
ranked=(folder/'effect-profile-ready-probe/include/rgn/motion/control/cbs/conflict_selection/ranked.h').read_text()
candidate=(root/'build/cbs-rank-pruning-20261009/candidate-sources/ranked.h').read_text()
start=candidate.index('    std::optional<CbsConflict>')
end=candidate.index('    template <class Context>', start)
body=candidate[start:end]
start_body=body.index(' {\n') if ' {\n' in body else body.index('{\n')
# Candidate is retained exactly, except its private selection guard and scope.
body=body[:start_body]+body[start_body:].replace('{\n','{\n        if (!std::getenv("RGN_CBS_DIAGNOSTIC_PRUNE")) return assess(context, options).conflict;\n        phase_profile::Scope phase(phase_profile::assessment);\n',1)
start=ranked.index('    std::optional<CbsConflict>');end=ranked.index('    template <class Context>',start)
ranked=ranked[:start]+body+ranked[end:]
ranked=ranked.replace('#include <cassert>','#include <cassert>\n#include <cstdlib>')
(include/'ranked.h').write_text(ranked)
failures=json.loads((root/'build/cbs-rank-pruning-20261009/rejected-corpus-regression.json').read_text())['modes'][0]['resource_failures']
keys=[(int(r['trial']),int(r['routes']),int(r['variant']),float(r['factor'])) for r in failures]
keys.append((0,1,0,1.25))
source=(root/'native/tests/cbs_minimal_composition_tests.cpp').read_text()
source=source.replace('    auto* memory = &owner.resource();', '    phase_profile::Session profile(receipt.metrics.expansions);\n    auto* memory = &owner.resource();')
needle='                const auto minimal = solve(inputs, settings, clock, MinimalComposition{});'
condition=' || '.join(f'(trial=={t}U && Routes=={r}U && variant=={v}U && factor=={f})' for t,r,v,f in keys)
source=source.replace(needle, f'''                if (!({condition})) continue;
                std::fprintf(stderr,"RGN_CBS_FOCUS{{\\"trial\\":%u,\\"routes\\":%zu,\\"variant\\":%u,\\"factor\\":%.17g}}\\n", trial, Routes, variant, factor);
'''+needle)
source=source.replace('    require(refusalChecked && table->info().agents == 0,','    require(table->info().agents == 0,')
source=source.replace('                if (!refusalChecked && std::isfinite(optimum)', '                if (false && !refusalChecked && std::isfinite(optimum)')
cpp=out/'cbs_minimal_composition_tests.cpp';cpp.write_text(source)
build=root/'build/Windows/editor'
entry=next(c for c in json.loads((build/'compile_commands.json').read_text()) if c['file'].endswith('cbs_minimal_composition_tests.cpp'))
args=[s.strip('"') for s in shlex.split(entry['command'],posix=False)]
args.insert(2,'-I'+str(folder/'effect-profile-ready-probe/include'))
args.insert(2,'-I'+str(out/'include'))
args.insert(2,'-I'+str(root/'native/tests'))
obj=out/'cbs_minimal_composition_tests.cpp.obj'
args[args.index('-o')+1]=str(obj);args[-1]=str(cpp)
with (out/'compile.log').open('w') as log:subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
ninja='C:/Program Files/JetBrains/CLion 2025.3/bin/ninja/win/x64/ninja.exe'
link=subprocess.check_output([ninja,'-C',str(build),'-t','commands','rgn.cbs-minimal-composition']).decode().splitlines()[-1]
start=link.index('"'+args[0]+'"');end=link.index(' &&',start)
linkargs=[s.strip('"') for s in shlex.split(link[start:end],posix=False)]
linkargs[linkargs.index('-o')+1]=str(out/'counterexamples.exe')
linkargs=[str(obj) if 'cbs_minimal_composition_tests.cpp.obj' in arg else arg for arg in linkargs]
with (out/'link.log').open('w') as log:subprocess.run(linkargs,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
import shutil
shutil.copy2(build/'tools/editor/libwinpthread-1.dll',out/'libwinpthread-1.dll')
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
(out/'inputs.json').write_text(json.dumps({'baseline_head':subprocess.check_output(['git','rev-parse','HEAD']).decode().strip(),
    'keys':keys,'compile_command':args,'link_command':linkargs,'CPU_qualification':False,
    'runner_sha256':digest(out/'counterexamples.exe'),'source_sha256':digest(cpp),'ranked_sha256':digest(include/'ranked.h'),
    'main_archive_sha256':digest(build/'native/librgn_native.a')},indent=2)+'\n')
print('29 retained counterexamples/control pairs compiled outside production')
