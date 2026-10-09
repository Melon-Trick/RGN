from pathlib import Path

folder = Path('build/cbs-refinement-ablation-20261009')
helper = (folder / 'phase_profile.h').read_text()
helper = helper.replace('#include <array>', '#include <array>\n#include <bit>')
helper = helper.replace('struct Expansion {', '''enum Service : std::size_t { residual, relativeHit, relativeMiss, enrichment, contactLookup, contactMiss, services };
enum Event : std::size_t { relativeHits, relativeMisses, relativeEvictions, contactHits, contactMisses, contactEvictions, enrichCalls, enrichBits, events };
struct Expansion {''')
helper = helper.replace('    bool complete{};', '    bool complete{};\n    std::size_t kind{}, fixedRoutes{}, routeChoices{}, firstChoices{}, secondChoices{};')
helper = helper.replace('    Phase phase{other};', '''    Phase phase{other};
    Service service{residual};
    std::array<std::array<std::size_t, services>, phases> serviceWork{};
    std::array<std::array<std::size_t, events>, phases> eventCounts{};''')
helper = helper.replace('e.cost, e.floor, e.estimate, e.complete ? "true" : "false");', 'e.cost, e.floor, e.estimate, e.complete ? "true" : "false");')
helper = helper.replace('            first = false;', '''            std::fprintf(stderr, ",\\\"partition\\\":{\\\"kind\\\":%zu,\\\"fixed_routes\\\":%zu,\\\"route_choices\\\":%zu,\\\"first_choices\\\":%zu,\\\"second_choices\\\":%zu}",
                         e.kind, e.fixedRoutes, e.routeChoices, e.firstChoices, e.secondChoices);
            std::fprintf(stderr, "}");
            first = false;''')
helper = helper.replace('\\\"complete\\\":%s}', '\\\"complete\\\":%s')
helper = helper.replace('        std::fprintf(stderr, "]}\\n");', '''        std::fprintf(stderr, "],\\\"service_work\\\":[");
        for (std::size_t p=0; p<phases; ++p) {
            std::fprintf(stderr, "%s[", p ? "," : "");
            for (std::size_t s=0;s<services;++s) std::fprintf(stderr,"%s%zu",s?",":"",serviceWork[p][s]);
            std::fprintf(stderr,"]");
        }
        std::fprintf(stderr, "],\\\"events\\\":[");
        for (std::size_t p=0;p<phases;++p) {
            std::fprintf(stderr,"%s[",p?",":"");
            for(std::size_t v=0;v<events;++v) std::fprintf(stderr,"%s%zu",v?",":"",eventCounts[p][v]);
            std::fprintf(stderr,"]");
        }
        std::fprintf(stderr,"]}\\n");''')
helper = helper.replace('inline void charge() noexcept { ++ledger.work[ledger.phase]; }', '''inline void charge() noexcept {
    ++ledger.work[ledger.phase];
    ++ledger.serviceWork[ledger.phase][ledger.service];
}
inline void event(Event value, std::size_t count=1) noexcept { ledger.eventCounts[ledger.phase][value]+=count; }
class ServiceScope {
public:
    explicit ServiceScope(Service next) noexcept : previous_(ledger.service) { ledger.service=next; }
    ~ServiceScope() { ledger.service=previous_; }
private:
    Service previous_;
};
template <class Node> void partition(const Node& node, std::size_t a, std::size_t b) noexcept {
    if(ledger.expansions.empty()) return;
    auto& e=ledger.expansions.back();
    for(auto mask:node.constraints.routes) {
        const auto choices=static_cast<std::size_t>(std::popcount(mask));
        e.routeChoices+=choices;
        e.fixedRoutes+=(choices==1);
    }
    e.firstChoices=static_cast<std::size_t>(std::popcount(node.constraints.routes[a]));
    e.secondChoices=static_cast<std::size_t>(std::popcount(node.constraints.routes[b]));
    e.kind=(e.firstChoices>1||e.secondChoices>1)?1:2;
}''')
(folder / 'effect_profile.h').write_text(helper)

builder = (folder / 'build_phase_probe.py').read_text().replace('phase-profile', 'effect-profile')
builder = builder.replace('f\'build/cbs-refinement-ablation-20261009/{variant}-probe\'',
                          'f\'build/cbs-refinement-ablation-20261009/{variant}-ready-probe\'')
builder = builder.replace("shutil.copy2(root / 'build/cbs-refinement-ablation-20261009/phase_profile.h', helper)",
                          "shutil.copy2(root / 'build/cbs-refinement-ablation-20261009/effect_profile.h', helper)")
insert = builder.index('header.write_text(replacement)')
extra = '''    override('relative_conflicts/boolean_storage.h', {
        '        if (a > b) {': '        phase_profile::ServiceScope service(phase_profile::relativeMiss);\\n        if (a > b) {',
        '        if (entry.key != *stored)\\n            entry = {*stored};':
            '        if (entry.key != *stored) {\\n            if (entry.known) phase_profile::event(phase_profile::relativeEvictions);\\n            entry = {*stored};\\n        }',
        '        if ((entry.known & bit) != 0) {':
            '        if ((entry.known & bit) != 0) {\\n            phase_profile::event(phase_profile::relativeHits);\\n            phase_profile::ServiceScope hitService(phase_profile::relativeHit);',
        '        const auto witness = oracle(a, first, b, second);':
            '        phase_profile::event(phase_profile::relativeMisses);\\n        const auto witness = oracle(a, first, b, second);',
        '            const auto certified = enrich(a, first, b, second, witness, entry.known, entry.hits);':
            '            phase_profile::event(phase_profile::enrichCalls);\\n            phase_profile::ServiceScope enrichService(phase_profile::enrichment);\\n            const auto certified = enrich(a, first, b, second, witness, entry.known, entry.hits);\\n            phase_profile::event(phase_profile::enrichBits, static_cast<std::size_t>(std::popcount(certified & ~entry.known)));',
        '#include <algorithm>': '#include <algorithm>\\n#include <bit>',
    })
    override('domains/relative.h', {
        '        if (!std::has_single_bit(node.constraints.routes[a]))':
            '        phase_profile::partition(node, a, b);\\n        if (!std::has_single_bit(node.constraints.routes[a]))',
    })
    contact = root / 'native/internal/rgn/planning/coordination/reservation_conflict_cache.h'
    code = contact.read_text().replace('#pragma once', '#pragma once\\n#include <rgn/motion/control/cbs/phase_profile.h>')
    patches = {
        '        expand();': '        phase_profile::ServiceScope lookup(phase_profile::contactLookup);\\n        expand();',
        '        if (entry.valid && entry.key == key)\\n            return entry.hit;':
            '        if (entry.valid && entry.key == key) {\\n            phase_profile::event(phase_profile::contactHits);\\n            return entry.hit;\\n        }',
        '        const auto hit = Index::conflict(first, second, radius, expand);':
            '        phase_profile::event(phase_profile::contactMisses);\\n        if(entry.valid) phase_profile::event(phase_profile::contactEvictions);\\n        phase_profile::ServiceScope miss(phase_profile::contactMiss);\\n        const auto hit = Index::conflict(first, second, radius, expand);',
    }
    for needle, patch in patches.items():
        assert code.count(needle)==1, needle
        code=code.replace(needle,patch)
    target=out/'include/rgn/planning/coordination/reservation_conflict_cache.h'
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(code)
'''
builder=builder[:insert]+extra+builder[insert:]
(folder / 'build_effect_probe.py').write_text(builder)
print('Prepared a private effects observer; no production edit')
