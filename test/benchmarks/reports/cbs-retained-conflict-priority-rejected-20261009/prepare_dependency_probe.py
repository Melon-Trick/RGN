from pathlib import Path

folder = Path('build/cbs-refinement-ablation-20261009')
builder = (folder / 'build_probe.py').read_text().replace('bound-profile', 'dependency-rank')
start = builder.index("elif variant == 'dependency-rank':")
end = builder.index('header.write_text(replacement)', start)
builder = builder[:start] + '''elif variant == 'dependency-rank':
    replacement = (root / 'native/internal/rgn/motion/control/cbs/execution_admission.h').read_text()
    def override(path, modifications):
        code = (root / ('native/internal/rgn/motion/control/cbs/' + path)).read_text()
        for needle, patch in modifications.items():
            assert code.count(needle) == 1, (path, needle)
            code = code.replace(needle, patch)
        target = out / ('include/rgn/motion/control/cbs/' + path)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(code)
    override('domains/relative.h', {
        '    template <class Context>\\n    void initialize(': 
            """    template <class Context>
    double retainedGain(Context& context, const Node& node, std::size_t a, std::size_t b) {
        double gain{};
        const auto current = context.cost(a, node.options[a]) + context.cost(b, node.options[b]);
        for (bool propagated : {false, true}) {
            const auto retained = CbsRetainedCompletePairMinimum{}(
                context, pairQuery(node, a, b, propagated), pairCosts_.cacheSlots());
            if (retained && retained->lowerBound)
                gain = std::max(gain, *retained->lowerBound - current);
        }
        return gain;
    }
    template <class Context>
    void initialize(""",
    })
    override('search/kernel.h', {
        'template <class Context, class Domain, class Frontier, class Node, class Selector, class Lifecycle>':
            """template <class Context, class Domain, class Node>
struct CbsRetainedRankContext : Context {
    Domain& domain;
    const Node& node;
    CbsRetainedRankContext(Context& context, Domain& owner, const Node& value)
        : Context(context), domain(owner), node(value) {}
    double priority(std::size_t a, std::size_t b) {
        if constexpr (requires { domain.retainedGain(*this, node, a, b); })
            return domain.retainedGain(*this, node, a, b);
        return 0.;
    }
};
template <class Context, class Domain, class Frontier, class Node, class Selector, class Lifecycle>""",
        '    lifecycle.enqueue(context, frontier, std::move(child), selector);':
            '    CbsRetainedRankContext rankContext(context, domain, *child);\\n    lifecycle.enqueue(rankContext, frontier, std::move(child), selector);',
        '    lifecycle.enqueue(context, frontier, std::move(root), selector);':
            '    CbsRetainedRankContext rankContext(context, domain, *root);\\n    lifecycle.enqueue(rankContext, frontier, std::move(root), selector);',
    })
    override('conflict_selection/ranked.h', {
        '#include <cassert>': '#include <cassert>\\n#include <utility>',
        '        double score{};': '        std::pair<double, double> score{};',
        '                    const auto value = Rank{}(context, options, first, second);':
            """                    const auto gain = [&] {
                        if constexpr (requires { context.priority(first, second); })
                            return context.priority(first, second);
                        return 0.;
                    }();
                    const std::pair value{gain, Rank{}(context, options, first, second)};""",
    })
''' + builder[end:]
# This candidate has no session instrumentation; preserve the original source.
start = builder.index("if variant == 'dependency-rank':\n    diagnostic_source")
end = builder.index('before = ', start)
builder = builder[:start] + builder[end:]
(folder / 'build_dependency_probe.py').write_text(builder)
