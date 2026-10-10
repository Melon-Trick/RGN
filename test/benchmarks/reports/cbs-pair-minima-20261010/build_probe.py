import hashlib
import json
import shlex
import shutil
import subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
BUILD=ROOT/'build/Windows/editor'
INCLUDE=OUT/'include'
OWNER=Path('rgn/motion/control/cbs')
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def override(name,changes):
    source=ROOT/'native/internal'/OWNER/name
    text=source.read_text(encoding='utf-8').replace('#pragma once','#pragma once\n#include <rgn/motion/control/cbs/minimum_profile.h>',1)
    for before,after in changes.items():
        assert text.count(before)==1,(name,before,text.count(before))
        text=text.replace(before,after)
    destination=INCLUDE/OWNER/name;destination.parent.mkdir(parents=True,exist_ok=True)
    destination.write_text(text,encoding='utf-8',newline='\n')

(INCLUDE/OWNER).mkdir(parents=True,exist_ok=True)
shutil.copyfile(OUT/'probe.h',INCLUDE/OWNER/'minimum_profile.h')
override('execution_admission.h',{'        ++expanded_;':'        ++expanded_;\n        minimum_profile::charge();'})
override('domains/relative.h',{
    '        const auto certificate = [&](std::size_t first, std::size_t second, double current) {':
    '        minimum_profile::PhaseScope phase(propagated ? minimum_profile::propagatedBound : minimum_profile::baseBound);\n        minimum_profile::event(minimum_profile::boundCalls);\n        const auto certificate = [&](std::size_t first, std::size_t second, double current) {'})
override('pairs/pair_estimate_slots.h',{
    '        const auto& entry = read(hash, maximum, expand, key, key);':
    '        minimum_profile::ServiceScope service(minimum_profile::pairRead);\n        minimum_profile::event(minimum_profile::scalarReads);\n        const auto& entry = read(hash, maximum, expand, key, key);',
    '        if (kind == CbsPairEstimateKind::route)\n            return scalar(entry, key);':
    '        if (kind == CbsPairEstimateKind::route) {\n            const auto observed = scalar(entry, key);\n            if(observed) minimum_profile::event(observed->exact ? minimum_profile::scalarHits : minimum_profile::scalarPartialHits);\n            return observed;\n        }',
    '        const auto& entry = read(hash, maximum, expand, minimum, first);':
    '        minimum_profile::ServiceScope service(minimum_profile::pairRead);\n        minimum_profile::event(minimum_profile::maskReads);\n        const auto& entry = read(hash, maximum, expand, minimum, first);',
    '        result.scalar = scalar(entry, first);':
    '        result.scalar = scalar(entry, first);\n        if (result.minimum) minimum_profile::event(result.minimum->exact ? minimum_profile::maskHits : minimum_profile::maskPartialHits);\n        if (result.scalar) minimum_profile::event(minimum_profile::primedScalarHits);',
    '        publish(entries_[hash % entries_.size()], encoded(key, kind, value));':
    '        if(entries_[hash % entries_.size()].kind != CbsPairEstimateKind::empty && !scalar(entries_[hash % entries_.size()],key)) minimum_profile::event(minimum_profile::scalarEvictions);\n        publish(entries_[hash % entries_.size()], encoded(key, kind, value));',
    '        publish(entries_[hash % entries_.size()], encoded(compact, kind, value));':
    '        if(entries_[hash % entries_.size()].kind != CbsPairEstimateKind::empty && !minimumIdentity(entries_[hash % entries_.size()],key)) minimum_profile::event(minimum_profile::maskEvictions);\n        publish(entries_[hash % entries_.size()], encoded(compact, kind, value));'})
override('pairs/memoized_pair_cost_bound.h',{
    '        if (cached && (cached->exact || (cached->cost && *cached->cost >= ceiling)))\n            return *cached;':
    '        if (cached && (cached->exact || (cached->cost && *cached->cost >= ceiling))) {\n            minimum_profile::event(minimum_profile::scalarReuses);\n            return *cached;\n        }\n        minimum_profile::ServiceScope service(minimum_profile::scalarSolve);\n        minimum_profile::event(minimum_profile::scalarAttempts);',
    '        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);\n        costs_.remember':
    '        minimum_profile::event(result.exact ? minimum_profile::scalarCompleted : minimum_profile::scalarPartial);\n        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);\n        costs_.remember'})
override('pairs/shared_probe_route_pair_minimum.h',{
    '        const CbsRoutePairMinimum kernel;':
    '        minimum_profile::ServiceScope service(minimum_profile::routeMinimum);\n        const CbsRoutePairMinimum kernel;',
    '            return *probe.minimum;':
    '        { minimum_profile::event(minimum_profile::maskReuses); return *probe.minimum; }',
    '        bool first = true;':
    '        minimum_profile::event(minimum_profile::maskAttempts);\n        bool first = true;',
    '        storage.rememberMinimum(key, slot, result, firstValue);':
    '        minimum_profile::event(result.exact ? minimum_profile::maskCompleted : minimum_profile::maskPartial);\n        storage.rememberMinimum(key, slot, result, firstValue);'})
override('pair_matching/monotone_retained_refinement.h',{
    '        if (!original.lowerBound || original.normalized || !opportunity':
    '        minimum_profile::event(minimum_profile::refinementCalls);\n        minimum_profile::ServiceScope service(minimum_profile::refinement);\n        if (!original.lowerBound || original.normalized || !opportunity',
    '            const auto alternative = bound(context, node, source, query, retained);':
    '            minimum_profile::event(minimum_profile::refinementCollected);\n            const auto alternative = bound(context, node, source, query, retained);',
    '                original.lowerBound = std::max(*original.lowerBound, *alternative->lowerBound);':
    '                if (*alternative->lowerBound > *original.lowerBound) minimum_profile::event(minimum_profile::refinementImproved);\n                original.lowerBound = std::max(*original.lowerBound, *alternative->lowerBound);'})

source=ROOT/'native/src/motion/control/navigation_cbs_reservations.cpp'
text=source.read_text(encoding='utf-8')
assert text.count('    NavigationReservationRecovery result;')==1
shadow=OUT/source.name
shadow.write_text(text.replace('    NavigationReservationRecovery result;',
    '    NavigationReservationRecovery result;\n    coordination_detail::minimum_profile::Session profiling(metrics.expansions);'),encoding='utf-8',newline='\n')
entry=next(e for e in json.loads((BUILD/'compile_commands.json').read_text(encoding='utf-8')) if e['file'].endswith('/navigation_cbs_reservations.cpp'))
args=shlex.split(entry['command']);compiler=args[0]
args.insert(1,'-I'+str(INCLUDE));obj=OUT/'navigation_cbs_reservations.cpp.obj'
args[args.index('-c')+1]=str(shadow);args[args.index('-o')+1]=str(obj)
archive=BUILD/'native/librgn_native.a';runner=BUILD/'tools/editor/rgn.editor-report.exe'
before={str(p.relative_to(ROOT)):digest(p) for p in (source,archive,runner)}
with (OUT/'compile.log').open('w',encoding='utf-8') as log: subprocess.run(args,cwd=BUILD,stdout=log,stderr=subprocess.STDOUT,check=True)
trial=OUT/'librgn_native.a';shutil.copyfile(archive,trial)
subprocess.run([str(Path(compiler).with_name('ar.exe')),'r',str(trial),str(obj)],check=True)
block=(BUILD/'build.ninja').read_text(encoding='utf-8').split('build tools/editor/rgn.editor-report.exe:',1)[1]
libs=next(line.split(' = ',1)[1] for line in block.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
libs=[str(trial) if s=='native/librgn_native.a' else s for s in libs]
exe=OUT/'rgn.editor-report.exe'
subprocess.run([compiler,'-O3','-DNDEBUG','tools/editor/CMakeFiles/rgn.editor-report.dir/src/report_main.cpp.obj','-o',str(exe),*libs],cwd=BUILD,check=True)
shutil.copyfile(BUILD/'tools/editor/libwinpthread-1.dll',OUT/'libwinpthread-1.dll')
assert before=={str(p.relative_to(ROOT)):digest(p) for p in (source,archive,runner)}
metadata={'head':subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),'production_before_after':before,
 'probe_runner_sha256':digest(exe),'compile_command':args,'changed_archive_objects':1,'CPU_qualification':False,
 'diagnostic_headers':{str(p.relative_to(INCLUDE)):digest(p) for p in INCLUDE.rglob('*.h')}}
(OUT/'inputs.json').write_text(json.dumps(metadata,indent=2),encoding='utf-8',newline='\n')
print('Single-object current exact/bounded observer built; production unchanged',flush=True)
