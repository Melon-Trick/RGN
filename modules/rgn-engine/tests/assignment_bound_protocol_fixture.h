#pragma once
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/pairs/retained_pair_probe_address.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_assignment_bound.h>
#include <rgn/motion/control/cbs/pair_matching/matching_objective_proof_contract.h>
#include <rgn/motion/control/cbs/pairs/estimate_contract.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cbs_assignment_bound_refinement_fixture.h"
namespace cbs_test::assignment_bound_protocol {
using namespace rgn::coordination_detail;
using assignment_bound_refinement::query;
using integral_clique::require;
struct Context {
    std::size_t count = 4;
    std::pmr::memory_resource* memory;
    std::array<double, 4> values{{0, 1, 2, 3}};
    std::size_t work = 0, limit = 1000000, unaryReads = 0;
    void expand() {
        if (++work > limit)
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::budgetExceeded);
    }
    double cost(std::size_t a, rgn::motion_detail::ReservationDepartureOption) {
        expand();
        ++unaryReads;
        return values[a];
    }
};
template <class Slots>
void seed(Slots& slots) {
    auto hints = CbsWordPairHistoryFactory{}(slots);
    std::size_t paid = 0;
    constexpr std::array<std::uint64_t, 6> gains{{2, 2, 0, 2, 0, 10}};
    for (std::size_t a = 0; a < 4; ++a)
        for (std::size_t b = a + 1; b < 4; ++b) {
            const auto gain = gains[integral_clique_matching::Context::index(a, b)];
            assignment_bound_refinement::publish(
                slots, hints, a, b, static_cast<double>(a + b + gain), gain > 0, paid);
        }
}
template <class Slots>
auto observed(Slots& slots, Context& context, unsigned mode) {
    return [&, mode](
               std::size_t a, std::size_t b, double) -> std::optional<CbsMatchingPairCertificate> {
        const auto address = *CbsRetainedPairProbeAddress::from(query(a, b));
        const auto value =
            slots.lookup(address.key, address.kind, address.hash, 2048, [&] { context.expand(); });
        if (mode == 1)
            return std::nullopt;
        if (mode == 2)
            return CbsMatchingPairCertificate{std::nullopt, false};
        if (mode == 5)
            throw std::runtime_error("retained host failure");
        require(value && value->exact && value->cost, "protocol retained observation incomplete");
        return CbsMatchingPairCertificate{mode == 4 ? *value->cost + .5 : *value->cost, mode == 3};
    };
}
inline auto proof() {
    const auto value = rgn::framework_detail::ExactDyadicSumCertificate::admit(4, 0, 1., 16., 0);
    if (!value)
        throw std::runtime_error("protocol proof refused");
    return *value;
}
struct MissingProof {};
struct ThrowingProof {
    rgn::framework_detail::ExactDyadicSumCertificate completeObjectiveProof() const;
};
struct MutableProof {
    rgn::framework_detail::ExactDyadicSumCertificate completeObjectiveProof() noexcept;
};
struct WrongProof {
    double completeObjectiveProof() const noexcept;
};
struct WrongObservation {
    double operator()(std::size_t, std::size_t, double) const;
};
struct MutableObservation {
    std::optional<CbsMatchingPairCertificate> operator()(std::size_t, std::size_t, double);
};
static_assert(CbsMatchingObjectiveProofProvider<CbsIntegralCliqueDisjointMatching>);
static_assert(!CbsMatchingObjectiveProofProvider<MissingProof>);
static_assert(!CbsMatchingObjectiveProofProvider<ThrowingProof>);
static_assert(!CbsMatchingObjectiveProofProvider<MutableProof>);
static_assert(!CbsMatchingObjectiveProofProvider<WrongProof>);
static_assert(!CbsRetainedGraphPairObservation<WrongObservation>);
static_assert(!CbsRetainedGraphPairObservation<MutableObservation>);
inline void expected(unsigned mode, const std::optional<CbsPairMatchingResult>& result) {
    if (mode == 0)
        require(result && result->lowerBound == 18. && !result->normalized,
                "global integer demand optimum changed");
    if (mode == 1)
        require(result && result->lowerBound == 6., "unknown forged a cost");
    if (mode == 2)
        require(result && !result->lowerBound, "paid complete noPath lost");
    if (mode == 4)
        require(!result, "off-lattice pair accepted");
}
template <class Slots>
std::size_t modes() {
    difference_bounds::BoundedMemory memory(150000);
    std::size_t completeWork = 0;
    {
        Slots slots(&memory);
        seed(slots);
        const CbsPairMetadataSource source(slots);
        const rgn::framework_detail::PrimalDualAssignment assignment;
        const CbsRetainedAssignmentBound bound(proof(), assignment);
        for (unsigned mode = 0; mode < 6; ++mode) {
            Context context{4, &memory};
            pair_matching::Node node;
            node.options.resize(4);
            node.cost = 6.;
            const auto reader = observed(slots, context, mode);
            bool threw = false;
            try {
                const auto result = bound(context, node, source, query, reader);
                expected(mode, result);
                if (mode == 0)
                    completeWork = context.work;
            } catch (const rgn::query_detail::QueryFailure& f) {
                require(mode == 3 && f.status == rgn::PathStatus::invalidRequest,
                        "normalized cache escaped immutable bound");
                threw = true;
            } catch (const std::runtime_error&) {
                require(mode == 5, "unexpected protocol failure");
                threw = true;
            }
            require(threw == (mode == 3 || mode == 5) && node.cost == 6.
                        && node.options.size() == 4,
                    "bound mutated/published its node");
            require(memory.liveBytes() == 2048 * Slots::entryBytes,
                    "protocol refusal retained scratch");
        }
    }
    require(memory.liveBytes() == 0 && completeWork > 0, "protocol owner lifetime");
    return completeWork;
}
template <class Slots>
void prefixes(std::size_t completeWork) {
    difference_bounds::BoundedMemory memory(150000);
    {
        Slots slots(&memory);
        seed(slots);
        const CbsPairMetadataSource source(slots);
        const rgn::framework_detail::PrimalDualAssignment assignment;
        const CbsRetainedAssignmentBound bound(proof(), assignment);
        for (std::size_t limit = 0; limit <= completeWork; ++limit) {
            Context context{4, &memory};
            context.limit = limit;
            pair_matching::Node node;
            node.options.resize(4);
            node.cost = 6.;
            const auto reader = observed(slots, context, 0);
            bool refused = false;
            try {
                const auto result = bound(context, node, source, query, reader);
                require(result && result->lowerBound == 18., "prefix completed a different bound");
            } catch (const rgn::query_detail::QueryFailure& f) {
                require(f.status == rgn::PathStatus::budgetExceeded && context.work == limit + 1,
                        "work prefix charge changed");
                refused = true;
            }
            require(refused == (limit < completeWork)
                        && memory.liveBytes() == 2048 * Slots::entryBytes,
                    "work refusal leaked or skipped admission");
        }
        Context context{65, &memory};
        pair_matching::Node node;
        node.options.resize(4);
        node.cost = 6.;
        const auto reader = observed(slots, context, 0);
        require(!bound(context, node, source, query, reader) && context.work == 0
                    && context.unaryReads == 0,
                "unsupported extent indexed unary inputs");
        context.count = 4;
        node.cost = 6.5;
        require(!bound(context, node, source, query, reader) && context.work == 0,
                "off-lattice base performed work");
    }
    require(memory.liveBytes() == 0, "prefix retained cache owner");
}
template <class Slots>
void admission() {
    const auto pool = 2048 * Slots::entryBytes;
    const auto extra = assignment_bound_refinement::scratchFootprint();
    for (const auto available : std::array<std::size_t, 4>{{0, 32, extra - 1, extra}}) {
        difference_bounds::BoundedMemory memory(pool + available);
        {
            Slots slots(&memory);
            seed(slots);
            const CbsPairMetadataSource source(slots);
            Context context{4, &memory};
            pair_matching::Node node;
            node.options.resize(4);
            node.cost = 6.;
            const auto reader = observed(slots, context, 0);
            const rgn::framework_detail::PrimalDualAssignment assignment;
            const CbsRetainedAssignmentBound bound(proof(), assignment);
            bool refused = false;
            try {
                const auto result = bound(context, node, source, query, reader);
                require(result && result->lowerBound == 18., "admitted workspace wrong result");
            } catch (const std::bad_alloc&) {
                refused = true;
            }
            require(refused == (available < extra) && memory.liveBytes() == pool,
                    "partial matrix/workspace admission retained bytes");
        }
        require(memory.liveBytes() == 0, "admission retained cache owner");
    }
}
struct SubstituteAssignment {
    unsigned mode;
    template <rgn::framework_detail::LinearAssignmentDomain Domain, class Allocator>
    rgn::framework_detail::LinearAssignmentStatus
    operator()(Domain& domain,
               rgn::framework_detail::LinearAssignmentWorkspace<Allocator>& storage) const {
        using rgn::framework_detail::LinearAssignmentStatus;
        domain.check();
        if (mode == 0)
            return LinearAssignmentStatus::noAssignment;
        if (mode == 1)
            return LinearAssignmentStatus::nonFinitePotential;
        for (std::size_t i = 1; i <= storage.extent.columns(); ++i)
            storage.owner[i] = i;
        if (mode == 2)
            storage.owner[1] = 0;
        if (mode == 4)
            storage.u[0] = std::numeric_limits<double>::quiet_NaN();
        return LinearAssignmentStatus::complete;
    }
};
template <class Slots>
void substitutions() {
    difference_bounds::BoundedMemory memory(150000);
    {
        Slots slots(&memory);
        seed(slots);
        const CbsPairMetadataSource source(slots);
        for (unsigned mode = 0; mode < 5; ++mode) {
            Context context{4, &memory};
            pair_matching::Node node;
            node.options.resize(4);
            node.cost = 6.;
            const auto reader = observed(slots, context, 0);
            const SubstituteAssignment assignment{mode};
            const CbsRetainedAssignmentBound bound(proof(), assignment);
            static_assert(CbsRetainedGraphBound<decltype(bound),
                                                Context,
                                                decltype(node),
                                                decltype(source),
                                                decltype(query),
                                                decltype(reader)>);
            const auto result = bound(context, node, source, query, reader);
            if (mode < 3)
                require(!result, "failed or malformed assignment forged feasibility");
            else
                require(result && result->lowerBound == 6.,
                        "integer certificate used floating potentials or assumed assignment "
                        "optimality");
            require(memory.liveBytes() == 2048 * Slots::entryBytes && node.cost == 6.,
                    "substitute assignment retained scratch/published node");
        }
    }
    require(memory.liveBytes() == 0, "substitute assignment retained owner");
}
inline void verify() {
    const auto a = modes<CbsPairEstimateSlots>(), b = modes<CbsPackedActorPairEstimateSlots>();
    require(a == b, "layouts alter work units");
    prefixes<CbsPairEstimateSlots>(a);
    prefixes<CbsPackedActorPairEstimateSlots>(b);
    admission<CbsPairEstimateSlots>();
    admission<CbsPackedActorPairEstimateSlots>();
    substitutions<CbsPairEstimateSlots>();
    substitutions<CbsPackedActorPairEstimateSlots>();
    std::cout
        << "global_bound_protocol_modes=12 layouts=2 budget_prefixes=" << 2 * (a + 1)
        << " pmr_thresholds=8 unsupported_and_numeric=4 structural_refusals=6 substitutions=10\n";
}
} // namespace cbs_test::assignment_bound_protocol
