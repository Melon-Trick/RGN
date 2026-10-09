#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pair_matching/integral_clique_disjoint.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/search/kernel.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::refinement_composition {
using namespace rgn::coordination_detail;
using integral_clique::require;
struct Calls {
    std::size_t eligibility = 0, refinement = 0;
    bool observed = false;
};
class Eligibility {
    Calls* calls_;
    bool opportunity_;

public:
    Eligibility(Calls& calls, bool opportunity) noexcept
        : calls_(&calls), opportunity_(opportunity) {}
    Eligibility(const Eligibility&) = delete;
    Eligibility& operator=(const Eligibility&) = delete;
    Eligibility(Eligibility&&) noexcept = default;
    Eligibility& operator=(Eligibility&&) noexcept = default;
    ~Eligibility() = default;
    template <CbsPairCachedHistorySource Source, class Hint, class Query>
    bool operator()(const Source&, const Hint&, const Query&, std::size_t) const noexcept {
        ++calls_->eligibility;
        return opportunity_;
    }
};
class Refinement {
    Calls* calls_;

public:
    explicit Refinement(Calls& calls) noexcept : calls_(&calls) {}
    Refinement(const Refinement&) = delete;
    Refinement& operator=(const Refinement&) = delete;
    Refinement(Refinement&&) noexcept = default;
    Refinement& operator=(Refinement&&) noexcept = default;
    ~Refinement() = default;
    template <class Matching, class Context, class Node, class Owner, class Query, class Retained>
    CbsPairMatchingResult operator()(const Matching&,
                                     bool opportunity,
                                     CbsPairMatchingResult original,
                                     Context&,
                                     Node&,
                                     Owner&,
                                     const Query&,
                                     const Retained&) const {
        ++calls_->refinement;
        calls_->observed = opportunity;
        return original;
    }
};
template <class Matching>
void sample(const Matching& matching, bool opportunity, bool supported) {
    difference_bounds::BoundedMemory memory(150000);
    Calls calls;
    {
        std::array<rgn::NavigationPreparedReservation, 4> routes{};
        for (auto& route : routes) {
            route.canWait = true;
            route.schedule.status = rgn::PathStatus::success;
            route.schedule.points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 2}};
        }
        std::size_t work = 0, admitted = 0;
        const auto earliest = [](std::size_t,
                                 std::optional<CbsOption>,
                                 std::span<const CbsFixedOccupancy>,
                                 std::optional<CbsOption> minimum,
                                 std::optional<std::size_t> route = std::nullopt) {
            return minimum.value_or(CbsOption{route.value_or(0), 0});
        };
        const auto oracle = [&](std::size_t a,
                                std::optional<CbsOption> previous,
                                std::span<const CbsFixedOccupancy> fixed,
                                std::optional<CbsOption> minimum,
                                std::optional<std::size_t> route =
                                    std::nullopt) -> std::optional<CbsOption> {
            return earliest(a, previous, fixed, minimum, route);
        };
        const auto conflict = [](std::size_t, CbsOption, std::size_t, CbsOption) { return false; };
        const auto cost = [](std::size_t, CbsOption option) {
            return 2. + static_cast<double>(option.tick);
        };
        const auto expand = [&] { ++work; };
        auto context = CbsSearchContext{routes.size(),
                                        std::size_t{2048},
                                        admitted,
                                        &memory,
                                        oracle,
                                        conflict,
                                        cost,
                                        expand,
                                        [](std::span<const CbsOption>) {}};
        using Domain = ReservationCbsRelativeStorageDomain<CbsDefaultDifferenceBoundsLayout,
                                                           Matching,
                                                           CbsDefaultRouteMaskStorage,
                                                           CbsPairEstimateSlots,
                                                           CbsWordPairHistoryFactory,
                                                           Refinement,
                                                           Eligibility>;
        Domain domain(rgn::motion_detail::ReservationCandidateView(routes),
                      16,
                      &memory,
                      matching,
                      Refinement(calls),
                      Eligibility(calls, opportunity));
        typename Domain::Node node(&memory);
        node.options.resize(routes.size());
        context.assignCost(node);
        domain.initialize(context, node);
        for (std::size_t pass = 1; pass <= 2; ++pass) {
            const auto bound = domain.prepare(context, node);
            require(bound && *bound == 8. && node.cost == 8.
                        && node.options.size() == routes.size(),
                    "injected refinement changed the immutable objective");
            require(calls.refinement == pass && calls.eligibility == (supported ? pass : 0)
                        && calls.observed == (supported && opportunity),
                    "relative consumer bypassed its injected policies");
        }
        require(work > 0 && admitted == 0, "refinement skipped paid work or admitted search nodes");
    }
    require(memory.liveBytes() == 0, "injected policy prolonged query ownership");
}
inline void verify() {
    const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(4, 0, 1., 16., 0);
    require(bool(proof), "composition objective refused");
    for (bool opportunity : {false, true}) {
        sample(CbsIntegralCliqueDisjointMatching(*proof), opportunity, true);
        sample(CbsDefaultPairMatching{}, opportunity, false);
    }
    std::cout << "matching_refinement_compositions=4 repeated_snapshots=8 move_only_policies=2 "
                 "unsupported_objective=declined\n";
}
} // namespace cbs_test::refinement_composition
