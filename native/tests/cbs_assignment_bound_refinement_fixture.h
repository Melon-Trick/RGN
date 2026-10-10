#pragma once
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/pairs/retained_pair_probe_address.h>
#include <rgn/motion/control/cbs/pair_matching/exact_dyadic_disjoint.h>
#include <rgn/motion/control/cbs/pair_matching/monotone_retained_refinement.h>
#include <rgn/motion/control/cbs/matching_refinement.h>
#include <rgn/motion/control/cbs/pair_matching/retained_identity_opportunity.h>
#include <rgn/motion/control/cbs/pair_matching/matching_refinement_eligibility_contract.h>
#include <rgn/motion/control/cbs/pairs/estimate_contract.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <type_traits>
#include <vector>

#include "cbs_greedy_group_loss_fixture.h"
#include "cbs_integral_clique_matching_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::assignment_bound_refinement {
using namespace rgn::coordination_detail;
using integral_clique::require;
struct Hints {
    std::uint64_t bits;
    template <class Query>
    std::uint64_t candidates(CbsRoutePairQuery, const Query&) const noexcept {
        return bits;
    }
};
inline CbsRoutePairQuery query(std::size_t a, std::size_t b) noexcept {
    return {a, b, 1, 1, 0, 0};
}

template <class Source>
class NoncopySource {
    const Source* source_;

public:
    explicit NoncopySource(const Source& source) noexcept : source_(&source) {}
    NoncopySource(const NoncopySource&) = delete;
    NoncopySource& operator=(const NoncopySource&) = delete;
    NoncopySource(NoncopySource&&) noexcept = default;
    NoncopySource& operator=(NoncopySource&&) noexcept = default;
    ~NoncopySource() = default;
    auto operator()() const noexcept {
        return (*source_)();
    }
    void record(CbsRoutePairQuery value) const noexcept {
        source_->record(value);
    }
    bool retained(CbsRoutePairQuery value) const noexcept {
        return source_->retained(value);
    }
};

template <class Slots, class Hint>
void publish(Slots& slots,
             Hint& hint,
             std::size_t a,
             std::size_t b,
             double value,
             bool positive,
             std::size_t& paid) {
    const auto address = *CbsRetainedPairProbeAddress::from(query(a, b));
    static_cast<void>(slots.lookup(address.key, address.kind, address.hash, 2048, [&] { ++paid; }));
    slots.remember(address.key, address.kind, address.hash, {value, true});
    const auto copied =
        slots.lookup(address.key, address.kind, address.hash, 2048, [&] { ++paid; });
    require(copied && copied->exact && copied->cost == value,
            "fixture publication lost the paid exact observation");
    if (positive)
        hint.record(query(a, b));
}

template <class Slots>
void opportunity() {
    difference_bounds::BoundedMemory memory(150000);
    std::size_t paid{};
    {
        Slots slots(&memory);
        const CbsPairMetadataSource source(slots);
        auto hints = CbsWordPairHistoryFactory{}(slots);
        const CbsRetainedIdentityOpportunity eligible;
        const NoncopySource opaque(source);
        static_assert(CbsPairCachedHistorySource<std::remove_cv_t<decltype(opaque)>>);
        static_assert(!std::is_copy_constructible_v<decltype(opaque)>);
        static_assert(CbsMatchingRefinementEligibility<CbsRetainedIdentityOpportunity,
                                                       decltype(source),
                                                       Hints,
                                                       decltype(query)>);
        require(!eligible(source, Hints{0}, query, 4) && paid == 0 && memory.peak == 0,
                "empty opportunity admitted work/pool");
        for (auto pair : std::array<std::array<std::size_t, 2>, 3>{{{0, 1}, {0, 2}, {1, 2}}})
            publish(slots, hints, pair[0], pair[1], 3., true, paid);
        const auto words = source();
        std::vector<std::uint32_t> before;
        before.reserve(words.size());
        for (std::size_t i = 0; i < words.size(); ++i)
            before.push_back(words.read(i));
        require(eligible(source, Hints{0}, query, 4)
                    && !eligible(source, Hints{~std::uint64_t{0}}, query, 4),
                "current identity difference lost its opportunity");
        require(eligible(opaque, Hints{0}, query, 4),
                "conforming noncopyable source lost substitution");
        for (std::size_t count : {0U, 1U, 2U, 65U})
            require(!eligible(source, Hints{0}, query, count),
                    "unsupported/no-third range admitted");
        const auto changed = [](std::size_t a, std::size_t b) noexcept {
            auto q = query(a, b);
            q.firstTick = 1;
            return q;
        };
        require(!eligible(source, Hints{0}, changed, 4),
                "changed snapshot invented an opportunity");
        for (std::size_t i = 0; i < words.size(); ++i)
            require(words.read(i) == before[i], "readonly opportunity mutated words");
        require(paid == 6 && memory.peak == 2048 * Slots::entryBytes,
                "opportunity admitted another read/pool");
    }
    require(memory.liveBytes() == 0, "opportunity extended owner lifetime");
}

inline std::size_t scratchFootprint() {
    difference_bounds::BoundedMemory memory(4096);
    {
        const auto extent = rgn::framework_detail::LinearAssignmentExtent::admit(4, 4);
        require(bool(extent), "scratch control extent refused");
        std::pmr::vector<std::uint64_t> unary(4, 0, &memory), weights(16, 0, &memory);
        const rgn::framework_detail::LinearAssignmentWorkspace<
            std::pmr::polymorphic_allocator<std::byte>>
            storage(*extent, std::pmr::polymorphic_allocator<std::byte>(&memory));
        require(unary.size() == 4 && weights.size() == 16 && storage.owner.size() == 5,
                "independent scratch control changed");
    }
    require(memory.liveBytes() == 0, "independent scratch control retained bytes");
    return memory.peak;
}
template <class Slots, class Refinement = CbsMonotoneRetainedRefinement<>>
void compare(const std::array<std::size_t, 4>& order, int exponent) {
    const auto quantum = std::ldexp(1., exponent);
    const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(
        4, 0, quantum, 16 * quantum, exponent);
    require(bool(proof), "refinement lattice refused");
    const auto edges = greedy_group_loss::weights(order);
    const auto baseline = greedy_group_loss::measure(*proof, edges, order, quantum, false);
    difference_bounds::BoundedMemory memory(150000);
    std::size_t paid{};
    {
        Slots slots(&memory);
        auto hints = CbsWordPairHistoryFactory{}(slots);
        std::array<double, 4> unary{};
        for (std::size_t a = 0; a < 4; ++a)
            unary[a] = static_cast<double>(order[a]) * quantum;
        for (std::size_t a = 0; a < 4; ++a)
            for (std::size_t b = a + 1; b < 4; ++b) {
                const auto edge = edges[integral_clique_matching::Context::index(a, b)];
                publish(slots,
                        hints,
                        a,
                        b,
                        unary[a] + unary[b] + static_cast<double>(edge) * quantum,
                        edge > 0,
                        paid);
            }
        integral_clique_matching::Context context{4, &memory, unary, edges};
        pair_matching::Node node;
        node.cost = 6 * quantum;
        node.options.resize(4);
        const auto retained =
            [&](std::size_t a, std::size_t b, double) -> std::optional<CbsMatchingPairCertificate> {
            const auto address = *CbsRetainedPairProbeAddress::from(query(a, b));
            const auto value = slots.lookup(
                address.key, address.kind, address.hash, 2048, [&] { context.expand(); });
            if (!value || !value->exact)
                return std::nullopt;
            return CbsMatchingPairCertificate{value->cost, false};
        };
        const CbsPairMatchingResult original{baseline.lower, false};
        const Refinement refine;
        auto result = refine(CbsIntegralCliqueDisjointMatching(*proof),
                             true,
                             original,
                             context,
                             node,
                             slots,
                             query,
                             retained);
        const auto optimum =
            static_cast<double>(6 + integral_clique::oracle(4, edges, 10)) * quantum;
        require(result.lowerBound && !result.normalized && *result.lowerBound >= baseline.lower
                    && *result.lowerBound <= optimum,
                "whole-bound refinement lost monotonicity/admissibility");
        const auto work = context.work;
        const auto unsupported = refine(CbsExactDyadicDisjointPairMatching(*proof),
                                        true,
                                        original,
                                        context,
                                        node,
                                        slots,
                                        query,
                                        retained);
        const auto declined = refine(CbsIntegralCliqueDisjointMatching(*proof),
                                     false,
                                     original,
                                     context,
                                     node,
                                     slots,
                                     query,
                                     retained);
        require(unsupported.lowerBound == original.lowerBound
                    && declined.lowerBound == original.lowerBound && context.work == work,
                "unsupported/declined refinement performed work");
        require(memory.liveBytes() == 2048 * Slots::entryBytes,
                "refinement retained its query scratch");
        require(memory.peak == 2048 * Slots::entryBytes + scratchFootprint(),
                "refinement differs from independent admitted scratch control");
    }
    require(memory.liveBytes() == 0, "refinement retained its owner/bitmap");
}
inline void verify() {
    opportunity<CbsPairEstimateSlots>();
    opportunity<CbsPackedActorPairEstimateSlots>();
    std::size_t cases{}, freeColumnCases{};
    for (int exponent : {-1074, -1022, -17, 0, 40, 900}) {
        std::array<std::size_t, 4> order{{0, 1, 2, 3}};
        do {
            compare<CbsPairEstimateSlots>(order, exponent);
            compare<CbsPackedActorPairEstimateSlots>(order, exponent);
            cases += 2;
            compare<CbsPairEstimateSlots, CbsDefaultMatchingRefinement>(order, exponent);
            compare<CbsPackedActorPairEstimateSlots, CbsDefaultMatchingRefinement>(order, exponent);
            freeColumnCases += 2;
        } while (std::next_permutation(order.begin(), order.end()));
    }
    require(cases == 288, "monotone refinement coverage changed");
    require(freeColumnCases == 288, "composed free-column refinement coverage changed");
    std::cout << "assignment_bound_refinement_cases=" << cases
              << " free_column_cases=" << freeColumnCases
              << " layouts=2 opportunity_readonly=passed unsupported_and_declined=passed pools=1\n";
}
} // namespace cbs_test::assignment_bound_refinement
