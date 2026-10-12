#pragma once

#include <rgn/motion/control/cbs/budget/contract.h>
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/pairs/pair_cache_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_selection.h>
#include <rgn/motion/control/cbs/route_mask_storage.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/reservation/candidate_view.h>

#include <cstddef>
#include <type_traits>

namespace rgn::coordination_detail {
// Validated immutable catalog/window captured under the caller's table read
// lock. Context covers these same agents and owns the shared PMR/accounting;
// settings, callbacks and catalog remain borrowed through this synchronous run.
struct CbsDomainCompositionInput {
    motion_detail::ReservationCandidateView agents;
    const NavigationReservationCbsSettings& settings;
    std::size_t delaySteps, maximumRoutes;
    double quantum, horizon, seconds;
};

// Static composition implements CbsDomainComposition without selecting the
// search algorithm or owning geometry, diagnostics, publication or a new ledger.
class CbsPhysicalDomainComposition {
public:
    template <class Context,
              CbsPairConflictOracle Witness,
              CbsWorkAdmission Expand,
              class Enrich,
              class Search>
    CbsSearchResult run(const CbsDomainCompositionInput& input,
                        Context& context,
                        const Witness& witness,
                        const Expand& expand,
                        const Enrich& enrich,
                        const Search& search) const {
        CbsSearchResult solved(context.memory);
        if (const auto admission = ReservationDelayBands::admit(input.agents,
                                                                input.delaySteps,
                                                                input.quantum,
                                                                input.horizon,
                                                                input.seconds,
                                                                expand))
            solved = relative(input, context, *admission, witness, expand, enrich, search);
        else
            solved.status = CbsSearchStatus::restartGeneral;
        if (solved.status == CbsSearchStatus::restartGeneral) {
            // Relative owners are already destroyed. PMR live charges release;
            // work/admissions/peak retain the same ledger through the restart.
            ReservationCbsOptionDomain domain;
            static_assert(CbsDomainSearchOperation<Search, Context, decltype(domain)>);
            solved = search(context, domain);
        }
        return solved;
    }

private:
    template <class Context, class Witness, class Expand, class Enrich, class Search>
    static CbsSearchResult relative(const CbsDomainCompositionInput& input,
                                    Context& context,
                                    const CbsRelativeTimeCertificate& admission,
                                    const Witness& witness,
                                    const Expand& expand,
                                    const Enrich& enrich,
                                    const Search& search) {
        return withCbsRelativeConflictKeyLayout(
            input.agents.size(),
            input.maximumRoutes,
            [&]<class KeyLayout>(std::type_identity<KeyLayout>) {
                ReservationRelativeConflictStorage<CbsDirectRelativeConflictSlot, KeyLayout>
                    conflicts(composeCbsCacheCapacity(
                                  input.settings,
                                  {input.agents.size(), input.maximumRoutes, input.delaySteps}),
                              input.settings.maximumBytes,
                              context.memory);
                auto relativeContext = context.withConflict(
                    [&](std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
                        return conflicts.conflict(a, first, b, second, witness, expand, enrich);
                    });
                return withCbsPairMatching(
                    admission, [&]<class Matching>(const Matching& matching) {
                        return domain(input, relativeContext, matching, search);
                    });
            });
    }

    template <class Context, class Matching, class Search>
    static CbsSearchResult domain(const CbsDomainCompositionInput& input,
                                  Context& context,
                                  const Matching& matching,
                                  const Search& search) {
        return withCbsRouteMaskStorage(input.maximumRoutes, [&]<class Masks>(const Masks&) {
            return withCbsDifferenceBoundsLayout(
                input.delaySteps, [&]<class Layout>(const Layout&) {
                    return withCbsPairCacheStorage(
                        input.agents.size(), [&]<class Cache>(std::type_identity<Cache>) {
                            ReservationCbsRelativeStorageDomain<Layout, Matching, Masks, Cache>
                                selected(input.agents, input.delaySteps, context.memory, matching);
                            static_assert(
                                CbsDomainSearchOperation<Search, Context, decltype(selected)>);
                            return search(context, selected);
                        });
                });
        });
    }
};
} // namespace rgn::coordination_detail
