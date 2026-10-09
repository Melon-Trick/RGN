from pathlib import Path
import argparse
import hashlib
import json
import shlex
import shutil
import subprocess

root = Path.cwd()
parser = argparse.ArgumentParser()
parser.add_argument('--variant', choices=('unrefined', 'unary', 'canonical', 'ees-ties', 'model-probe', 'phase-profile'), default='unrefined')
variant = parser.parse_args().variant
build = root / 'build/Windows/editor'
out = root / ('build/cbs-refinement-ablation-20261009/probe' if variant == 'unrefined'
              else f'build/cbs-refinement-ablation-20261009/{variant}-probe')
out.mkdir(exist_ok=False)
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
headers = {'unrefined': 'matching_refinement.h', 'unary': 'domains/relative.h',
           'canonical': 'conflict_selection/configured.h', 'ees-ties': 'search/ees_search.h',
           'model-probe': 'search/ees_search.h', 'phase-profile': 'execution_admission.h'}
header = out / ('include/rgn/motion/control/cbs/' + headers[variant])
header.parent.mkdir(parents=True)
replacement = '''#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_refinement_contract.h>
#include <rgn/motion/control/cbs/pair_matching/triangle_free_cycle_opportunity.h>
namespace rgn::coordination_detail {
struct CbsUnrefinedMatching {
    template <class Matching, class Context, class Node, class Owner, class Query, class Retained>
    CbsPairMatchingResult operator()(const Matching&, bool, CbsPairMatchingResult original,
                                     Context&, Node&, Owner&, const Query&, const Retained&) const {
        return original;
    }
};
using CbsDefaultMatchingRefinement = CbsUnrefinedMatching;
using CbsDefaultMatchingRefinementEligibility = CbsTriangleFreeCycleOpportunity;
}
'''
if variant == 'unary':
    original = (root / 'native/internal/rgn/motion/control/cbs/domains/relative.h').read_text()
    start = original.index('    template <class Context>\n    std::optional<double> prepare(')
    end = original.index('    template <class Context>\n    void initialize(', start)
    replacement = original[:start] + '''    template <class Context>
    std::optional<double> prepare(Context&, Node& node) {
        return node.cost;
    }
''' + original[end:]
elif variant == 'canonical':
    replacement = (root / 'native/internal/rgn/motion/control/cbs/conflict_selection/configured.h').read_text()
    needle = 'std::pair{NavigationReservationCbsSearchAlgorithm::estimatedArrival,\n                              std::size_t{1}}'
    assert replacement.count(needle) == 1
    replacement = replacement.replace(needle, needle.replace('size_t{1}', 'size_t{0}'))
elif variant == 'ees-ties':
    replacement = (root / 'native/internal/rgn/motion/control/cbs/search/ees_search.h').read_text()
    substitutions = {
        '#include <optional>': '#include <optional>\n#include <tuple>',
        'return entry.observation.lowerBound;':
            'return std::tuple{entry.observation.lowerBound, entry.observation.assessment.count, entry.estimate};',
        'return entry.estimate;':
            'return std::tuple{entry.estimate, entry.observation.lowerBound, entry.observation.assessment.count};',
        '        if (first.estimate != second.estimate)\n':
            '        if (first.observation.lowerBound != second.observation.lowerBound)\n'
            '            return first.observation.lowerBound < second.observation.lowerBound;\n'
            '        if (first.estimate != second.estimate)\n',
    }
    for needle, patch in substitutions.items():
        assert replacement.count(needle) == 1, needle
        replacement = replacement.replace(needle, patch)
elif variant == 'model-probe':
    replacement = (root / 'native/internal/rgn/motion/control/cbs/search/ees_search.h').read_text()
    changes = {
        '#include <concepts>': '#include <concepts>\n#include <cstdio>\n#include <cstdlib>',
        'public:\n    double estimate': '''public:
    ~CbsEesErrors() {
        std::fprintf(stderr, "rgn_ees_model regulated=%d samples=%zu estimates=%zu divergent=%zu cost_error=%.17Lg distance_error=%.17Lg\\n",
                     regulate_, samples_, estimates_, divergent_, costError_, distanceError_);
    }
    double estimate''',
        '''        const long double denominator = 1.L - distanceError_;
        if (!samples_ || denominator <= 0)
            return node.lowerBound;''': '''        ++estimates_;
        long double denominator = 1.L - distanceError_;
        if (!samples_)
            return node.lowerBound;
        if (denominator <= 0) {
            ++divergent_;
            if (!regulate_)
                return node.lowerBound;
            denominator = .1L;
        }''',
        '    std::size_t samples_{};': '''    const bool regulate_{std::getenv("RGN_CBS_PROBE_REGULARIZE") != nullptr};
    mutable std::size_t estimates_{}, divergent_{};
    std::size_t samples_{};''',
    }
    for needle, patch in changes.items():
        assert replacement.count(needle) == 1, needle
        replacement = replacement.replace(needle, patch)
elif variant == 'phase-profile':
    helper = out / 'include/rgn/motion/control/cbs/phase_profile.h'
    shutil.copy2(root / 'build/cbs-refinement-ablation-20261009/phase_profile.h', helper)
    replacement = (root / 'native/internal/rgn/motion/control/cbs/execution_admission.h').read_text()
    replacement = replacement.replace('#include <functional>', '#include <functional>\n#include <rgn/motion/control/cbs/phase_profile.h>')
    assert replacement.count('        ++expanded_;') == 1
    replacement = replacement.replace('        ++expanded_;', '        ++expanded_;\n        phase_profile::charge();')
    def override(path, modifications):
        code = (root / ('native/internal/rgn/motion/control/cbs/' + path)).read_text()
        code = code.replace('#pragma once', '#pragma once\n#include <rgn/motion/control/cbs/phase_profile.h>', 1)
        for needle, patch in modifications.items():
            assert code.count(needle) == 1, (path, needle)
            code = code.replace(needle, patch)
        target = out / ('include/rgn/motion/control/cbs/' + path)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(code)
    override('search/kernel.h', {
        '    const auto bound = domain.prepare(context, node);':
            '    phase_profile::Scope phase(phase_profile::bound);\n    const auto bound = domain.prepare(context, node);',
        '    using Node = CbsSearchNode<typename Domain::State>;\n    auto root':
            '    phase_profile::Scope phase(phase_profile::setup);\n    using Node = CbsSearchNode<typename Domain::State>;\n    auto root',
        '    lifecycle.enqueue(context, frontier, std::move(child), selector);':
            '    lifecycle.enqueue(context, frontier, std::move(child), selector);\n    phase_profile::child();',
        '        context.expand();': '        phase_profile::ExpansionScope expansion;\n        context.expand();',
        '        auto node = frontier.pop();': '        auto node = frontier.pop();\n        expansion.node(*node);',
        '            result.status = CbsSearchStatus::success;':
            '            expansion.complete();\n            result.status = CbsSearchStatus::success;',
        '        auto branches = domain.split(context, *node, conflict->first, conflict->second);':
            '        auto branches = [&] { phase_profile::Scope phase(phase_profile::split); return domain.split(context, *node, conflict->first, conflict->second); }();',
        '        lifecycle.expanded(frontier);':
            '        lifecycle.expanded(frontier);\n        expansion.complete();',
        '        static_cast<void>(retention(context, frontier, node));':
            '        { phase_profile::Scope phase(phase_profile::retention); static_cast<void>(retention(context, frontier, node)); }',
    })
    override('conflict_selection/ranked.h', {
        '        assert(options.size() == context.count);':
            '        phase_profile::Scope phase(phase_profile::assessment);\n        assert(options.size() == context.count);',
    })
    override('search/ees_search.h', {
        '        selected_ = nodes_[chosen].observation;':
            '        phase_profile::selected(nodes_[chosen].observation.assessment.count, chosen == focal ? 1 : chosen == open ? 2 : 3, nodes_[chosen].estimate);\n        selected_ = nodes_[chosen].observation;',
    })
header.write_text(replacement)
entries = json.loads((build / 'compile_commands.json').read_text())
command = next(c for c in entries if c['file'].endswith('navigation_cbs_reservations.cpp'))
args = [s.strip('"') for s in shlex.split(command['command'], posix=False)]
compiler = args[0]
args.insert(2, '-I' + str(out / 'include'))
obj = out / 'navigation_cbs_reservations.cpp.obj'
args[args.index('-o') + 1] = str(obj)
archive = build / 'native/librgn_native.a'
runner = build / 'tools/editor/rgn.editor-report.exe'
source = root / 'native/src/motion/control/navigation_cbs_reservations.cpp'
if variant == 'phase-profile':
    diagnostic_source = out / source.name
    code = source.read_text()
    assert code.count('    NavigationReservationRecovery result;') == 1
    code = code.replace('    NavigationReservationRecovery result;',
        '    NavigationReservationRecovery result;\n    coordination_detail::phase_profile::Session profiling(metrics.expansions);')
    diagnostic_source.write_text(code)
    args = [str(diagnostic_source) if Path(arg) == source else arg for arg in args]
before = {p.name: digest(p) for p in (source, archive, runner)}
metadata = {'baseline_head': subprocess.check_output(['git', 'rev-parse', 'HEAD']).decode().strip(),
            'variant': variant,
            'baseline': before, 'compile_command': args,
            'replacement_header_sha256': digest(header), 'CPU_qualification': False}
metadata['cbs_source_inputs'] = {
    str(p.relative_to(root)): digest(p)
    for p in sorted((root / 'native/internal/rgn/motion/control/cbs').rglob('*.h'))
}
metadata['diagnostic_headers_sha256'] = {str(p.relative_to(out)): digest(p)
                                       for p in sorted((out / 'include').rglob('*.h'))}
(out / 'inputs.json').write_text(json.dumps(metadata, indent=2) + '\n')
with (out / 'compile.log').open('w') as log:
    subprocess.run(args, cwd=build, stdout=log, stderr=subprocess.STDOUT, check=True)
trial = out / 'librgn_native.a'
shutil.copy2(archive, trial)
subprocess.run([str(Path(compiler).with_name('ar.exe')), 'r', str(trial), str(obj)], check=True)
ninja = 'C:/Program Files/JetBrains/CLion 2025.3/bin/ninja/win/x64/ninja.exe'
link = subprocess.check_output([ninja, '-C', str(build), '-t', 'commands', 'rgn.editor-report']).decode().splitlines()[-1]
start = link.index('"' + compiler + '"')
end = link.index(' &&', start)
linkargs = [s.strip('"') for s in shlex.split(link[start:end], posix=False)]
linkargs[linkargs.index('-o') + 1] = str(out / 'rgn.editor-report.exe')
linkargs = [str(trial) if s == 'native/librgn_native.a' else s for s in linkargs
            if not s.startswith('-Wl,--out-implib,')]
with (out / 'link.log').open('w') as log:
    subprocess.run(linkargs, cwd=build, stdout=log, stderr=subprocess.STDOUT, check=True)
assert before == {p.name: digest(p) for p in (source, archive, runner)}
shutil.copy2(build / 'tools/editor/libwinpthread-1.dll', out / 'libwinpthread-1.dll')
metadata.update(candidate_runner_sha256=digest(out / 'rgn.editor-report.exe'), link_command=linkargs)
(out / 'inputs.json').write_text(json.dumps(metadata, indent=2) + '\n')
print('Single-object unrefined probe built; production unchanged', flush=True)
