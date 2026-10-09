from pathlib import Path
import hashlib,json,shlex,shutil,subprocess
root=Path.cwd();build=root/'build/Windows/editor';out=root/'build/cbs-ees-minimal-ablation-20261009';out.mkdir(exist_ok=False)
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
header=out/'include/rgn/motion/control/cbs/domain_composition.h';header.parent.mkdir(parents=True)
header.write_text("""#pragma once
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <cstddef>
namespace rgn::coordination_detail {
struct CbsDomainCompositionInput {
    motion_detail::ReservationCandidateView agents;
    const NavigationReservationCbsSettings& settings;
    std::size_t delaySteps, maximumRoutes;
    double quantum, horizon, seconds;
};
class CbsPhysicalDomainComposition {
public:
    template <class Context, CbsPairConflictOracle Witness, CbsWorkAdmission Expand,
              class Enrich, class Search>
    CbsSearchResult run(const CbsDomainCompositionInput&, Context& context,
                        const Witness&, const Expand&, const Enrich&, const Search& search) const {
        ReservationCbsOptionDomain domain;
        static_assert(CbsDomainSearchOperation<Search, Context, decltype(domain)>);
        return search(context, domain);
    }
};
}
""")
entries=json.loads((build/'compile_commands.json').read_text());command=next(c for c in entries if c['file'].endswith('navigation_cbs_reservations.cpp'))
args=[s.strip('"') for s in shlex.split(command['command'],posix=False)]
compiler=args[0];args.insert(2,'-I'+str(out/'include'));object_file=out/'navigation_cbs_reservations.cpp.obj';args[args.index('-o')+1]=str(object_file)
source=root/'native/src/motion/control/navigation_cbs_reservations.cpp';archive=build/'native/librgn_native.a';runner=build/'tools/editor/rgn.editor-report.exe';before={'source':digest(source),'archive':digest(archive),'runner':digest(runner)}
metadata={'baseline_head':subprocess.check_output(['git','rev-parse','HEAD']).decode().strip(),'baseline':before,'compile_command':args,'replacement_header_sha256':digest(header),'source_type':'one native object substituted through the existing domain composition contract','CPU_qualification':False}
(out/'inputs.json').write_text(json.dumps(metadata,indent=2)+'\n')
with (out/'compile.log').open('w') as log:subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
trial_archive=out/'librgn_native.a';shutil.copy2(archive,trial_archive)
ar=Path(compiler).with_name('ar.exe')
subprocess.run([str(ar),'r',str(trial_archive),str(object_file)],check=True)
# Recover the existing editor link inputs, using structured arguments, no shell.
ninja='C:/Program Files/JetBrains/CLion 2025.3/bin/ninja/win/x64/ninja.exe'
link=subprocess.check_output([ninja,'-C',str(build),'-t','commands','rgn.editor-report']).decode().splitlines()[-1]
start=link.index('"'+compiler+'"');end=link.index(' &&',start)
linkargs=[s.strip('"') for s in shlex.split(link[start:end],posix=False)]
linkargs[linkargs.index('-o')+1]=str(out/'rgn.editor-report.exe')
linkargs=[str(trial_archive) if s=='native/librgn_native.a' else s for s in linkargs if not s.startswith('-Wl,--out-implib,')]
with (out/'link.log').open('w') as log:subprocess.run(linkargs,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
assert before=={'source':digest(source),'archive':digest(archive),'runner':digest(runner)}
shutil.copy2(build/'tools/editor/libwinpthread-1.dll',out/'libwinpthread-1.dll')
metadata.update(candidate_runner_sha256=digest(out/'rgn.editor-report.exe'),candidate_archive_sha256=digest(trial_archive),link_command=linkargs)
(out/'inputs.json').write_text(json.dumps(metadata,indent=2)+'\n')
print('Isolated minimal composition runner built; main inputs unchanged',flush=True)
