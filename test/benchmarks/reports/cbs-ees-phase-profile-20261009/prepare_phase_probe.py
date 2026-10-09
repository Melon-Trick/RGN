from pathlib import Path

folder = Path('build/cbs-refinement-ablation-20261009')
builder = (folder / 'build_probe.py').read_text().replace('bound-profile', 'phase-profile').replace('bound_profile', 'phase_profile')
start = builder.index("elif variant == 'phase-profile':")
end = builder.index('header.write_text(replacement)', start)
builder = builder[:start] + '''elif variant == 'phase-profile':
    helper = out / 'include/rgn/motion/control/cbs/phase_profile.h'
    shutil.copy2(root / 'build/cbs-refinement-ablation-20261009/phase_profile.h', helper)
    replacement = (root / 'native/internal/rgn/motion/control/cbs/execution_admission.h').read_text()
    replacement = replacement.replace('#include <functional>', '#include <functional>\\n#include <rgn/motion/control/cbs/phase_profile.h>')
    assert replacement.count('        ++expanded_;') == 1
    replacement = replacement.replace('        ++expanded_;', '        ++expanded_;\\n        phase_profile::charge();')
    def override(path, modifications):
        code = (root / ('native/internal/rgn/motion/control/cbs/' + path)).read_text()
        code = code.replace('#pragma once', '#pragma once\\n#include <rgn/motion/control/cbs/phase_profile.h>', 1)
        for needle, patch in modifications.items():
            assert code.count(needle) == 1, (path, needle)
            code = code.replace(needle, patch)
        target = out / ('include/rgn/motion/control/cbs/' + path)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(code)
    override('search/kernel.h', {
        '    const auto bound = domain.prepare(context, node);':
            '    phase_profile::Scope phase(phase_profile::bound);\\n    const auto bound = domain.prepare(context, node);',
        '    using Node = CbsSearchNode<typename Domain::State>;\\n    auto root':
            '    phase_profile::Scope phase(phase_profile::setup);\\n    using Node = CbsSearchNode<typename Domain::State>;\\n    auto root',
        '    lifecycle.enqueue(context, frontier, std::move(child), selector);':
            '    lifecycle.enqueue(context, frontier, std::move(child), selector);\\n    phase_profile::child();',
        '        context.expand();': '        phase_profile::ExpansionScope expansion;\\n        context.expand();',
        '        auto node = frontier.pop();': '        auto node = frontier.pop();\\n        expansion.node(*node);',
        '            result.status = CbsSearchStatus::success;':
            '            expansion.complete();\\n            result.status = CbsSearchStatus::success;',
        '        auto branches = domain.split(context, *node, conflict->first, conflict->second);':
            '        auto branches = [&] { phase_profile::Scope phase(phase_profile::split); return domain.split(context, *node, conflict->first, conflict->second); }();',
        '        lifecycle.expanded(frontier);':
            '        lifecycle.expanded(frontier);\\n        expansion.complete();',
        '        static_cast<void>(retention(context, frontier, node));':
            '        { phase_profile::Scope phase(phase_profile::retention); static_cast<void>(retention(context, frontier, node)); }',
    })
    override('conflict_selection/ranked.h', {
        '        assert(options.size() == context.count);':
            '        phase_profile::Scope phase(phase_profile::assessment);\\n        assert(options.size() == context.count);',
    })
    override('search/ees_search.h', {
        '        selected_ = nodes_[chosen].observation;':
            '        phase_profile::selected(nodes_[chosen].observation.assessment.count, chosen == focal ? 1 : chosen == open ? 2 : 3, nodes_[chosen].estimate);\\n        selected_ = nodes_[chosen].observation;',
    })
''' + builder[end:]
(folder / 'build_phase_probe.py').write_text(builder)
