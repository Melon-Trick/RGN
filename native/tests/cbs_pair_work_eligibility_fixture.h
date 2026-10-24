#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/motion/control/cbs/pair_matching/physical_pair_work.h>
#include <rgn/motion/control/cbs/pair_matching/snapshot_physical_pair_work.h>
#include <rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h>

#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>

#include "cbs_disjoint_group_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::pair_work_eligibility {
using namespace rgn::coordination_detail;
struct Forwarded {
    template <class Context, class Node>
    bool operator()(Context& context, const Node& node, std::size_t a, std::size_t b) const {
        return CbsPhysicalPairWorkEligibility{}(context, node, a, b);
    }
};
struct Decline {
    template <class Context, class Node>
    bool operator()(Context&, const Node&, std::size_t, std::size_t) const {
        return false;
    }
};
struct Mutable {
    bool operator()(pair_matching::Context&, const pair_matching::Node&, std::size_t, std::size_t);
};
struct Wrong {
    int
    operator()(pair_matching::Context&, const pair_matching::Node&, std::size_t, std::size_t) const;
};
struct MutatesNode {
    bool operator()(pair_matching::Context&, pair_matching::Node&, std::size_t, std::size_t) const;
};
static_assert(!CbsPairWorkEligibility<Mutable, pair_matching::Context, pair_matching::Node>);
static_assert(!CbsPairWorkEligibility<Wrong, pair_matching::Context, pair_matching::Node>);
static_assert(!CbsPairWorkEligibility<MutatesNode, pair_matching::Context, pair_matching::Node>);
static_assert(CbsPairWorkEligibility<Forwarded, pair_matching::Context, pair_matching::Node>);
static_assert(CbsPairWorkEligibility<Decline, pair_matching::Context, pair_matching::Node>);

struct OptionalContact {
    std::optional<double> contact;
    template <class Option>
    std::optional<double> conflict(std::size_t, Option, std::size_t, Option) const {
        return contact;
    }
};
inline void optionalContacts() {
    pair_matching::Node node;
    node.options.resize(2);
    for (const auto value :
         {std::optional<double>{}, std::optional<double>{0.}, std::optional<double>{1.}}) {
        OptionalContact context{value};
        if (CbsPhysicalPairWorkEligibility{}(context, node, 0, 1) != value.has_value())
            throw std::runtime_error("physical work lost the optional zero-time contact");
    }
    std::cout << "work_eligibility_optional_contacts=3\n";
}

template <class Eligibility>
struct Composition {
    std::size_t mode{};
    template <class Context, class Node, class Oracle>
    CbsPairMatchingResult operator()(Context& context, Node& node, const Oracle& oracle) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, disjoint_groups::Selector{mode}, sum, Eligibility{});
    }
};

inline void declines() {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 2U, 8U, 24U, 64U})
        for (std::size_t seed : {0U, 3U, 7U, 17U}) {
            const auto result = pair_matching::run(
                Composition<Decline>{}, count, seed, 0, 10000, rgn::PathStatus::budgetExceeded);
            if (result.bound != result.nodeCost || result.calls != 0 || result.normalized
                || result.work != count * (count ? count - 1 : 0) / 2)
                throw std::runtime_error("declined work changed the bound or pair admissions");
            for (const auto& event : result.trace)
                if (event.kind != 0)
                    throw std::runtime_error("metadata decline queried geometry/cost/oracle");
            ++cases;
        }
    std::cout << "work_eligibility_declines=" << cases << " structural_refusals=3\n";
}
struct SnapshotContext {
    std::size_t calls{};
    bool refuse{};
    bool
    conflict(std::size_t, pair_matching::Option first, std::size_t, pair_matching::Option second) {
        ++calls;
        if (refuse)
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::cancelled);
        return first.route != 0 || second.route != 0 || first.tick != 0 || second.tick != 0;
    }
};
inline void snapshotExtents() {
    std::size_t pairs{};
    for (std::size_t count : {0U, 1U, 2U, 3U, 8U, 24U, 64U, 65U, 128U}) {
        pair_matching::Node node;
        node.options.resize(count);
        SnapshotContext context;
        CbsSnapshotPhysicalPairWork eligible(node.options);
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b) {
                if (eligible(context, node, a, b))
                    throw std::runtime_error("snapshot invented a physical conflict");
                ++pairs;
            }
        const auto firstCalls = context.calls;
        eligible.reuseClearPairs();
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b)
                if (eligible(context, node, a, b))
                    throw std::runtime_error("snapshot clear reuse changed the answer");
        if (context.calls != firstCalls * (count <= 64 ? 1 : 2))
            throw std::runtime_error("snapshot extent bypassed its physical fallback");
    }
    std::cout << "snapshot_extents=9 snapshot_clear_pairs=" << pairs << '\n';
}
inline void snapshotIdentities() {
    pair_matching::Node node;
    node.options.resize(3);
    SnapshotContext context;
    CbsSnapshotPhysicalPairWork eligible(node.options);
    if (eligible(context, node, 0, 1))
        throw std::runtime_error("snapshot identity fixture was not clear");
    eligible.reuseClearPairs();
    for (const auto changed : {pair_matching::Option{1, 0}, pair_matching::Option{0, 1}}) {
        node.options[0] = changed;
        if (!eligible(context, node, 0, 1))
            throw std::runtime_error("snapshot reused clearance after route/departure mutation");
    }
    node.options[0] = {};
    node.options[1].tick = 1;
    if (!eligible(context, node, 0, 1) || context.calls != 4)
        throw std::runtime_error("snapshot ignored the second participant identity");
    std::cout << "snapshot_changed_identities=3\n";
}
inline void snapshotPositiveAndRefused() {
    pair_matching::Node node;
    node.options.resize(2);
    node.options[0].tick = 1;
    SnapshotContext context;
    CbsSnapshotPhysicalPairWork positive(node.options);
    if (!positive(context, node, 0, 1))
        throw std::runtime_error("snapshot lost a positive contact");
    positive.reuseClearPairs();
    if (!positive(context, node, 0, 1) || context.calls != 2)
        throw std::runtime_error("snapshot retained positive diagnostics");
    node.options[0] = {};
    CbsSnapshotPhysicalPairWork refused(node.options);
    context.refuse = true;
    try {
        static_cast<void>(refused(context, node, 0, 1));
        throw std::runtime_error("snapshot swallowed the borrowed oracle refusal");
    } catch (const rgn::query_detail::QueryFailure& failure) {
        if (failure.status != rgn::PathStatus::cancelled)
            throw;
    }
    refused.reuseClearPairs();
    context.refuse = false;
    if (refused(context, node, 0, 1) || context.calls != 4)
        throw std::runtime_error("snapshot retained an unfinished answer");
    std::cout << "snapshot_positive_and_refused=2\n";
}
inline void snapshotAdmissions() {
    difference_bounds::BoundedMemory memory(4096);
    pair_matching::Context context{3, &memory, {}, 3, 100, 0, rgn::PathStatus::cancelled};
    pair_matching::Node node;
    node.options.resize(3);
    node.cost = 6.;
    CbsSnapshotPhysicalPairWork eligible(node.options);
    const auto certificate = [](std::size_t, std::size_t, double) -> CbsMatchingPairCertificate {
        throw std::runtime_error("clear snapshot reached the pair cost certificate");
    };
    const CbsDefaultPairMatching matching;
    static_assert(CbsPairMatchingEligibilityPolicy<decltype(matching),
                                                   decltype(context),
                                                   decltype(node),
                                                   decltype(certificate),
                                                   decltype(eligible)>);
    const auto first = matching(context, node, certificate, eligible);
    eligible.reuseClearPairs();
    const auto second = matching(context, node, certificate, eligible);
    if (first.lowerBound != second.lowerBound || first.normalized || second.normalized
        || context.work != 6 || context.trace.size() != 9 || memory.liveBytes())
        throw std::runtime_error("cached declines changed admissions, bound or scratch ownership");
    context.limit = context.work;
    try {
        static_cast<void>(matching(context, node, certificate, eligible));
        throw std::runtime_error("snapshot reuse bypassed cancellation admission");
    } catch (const rgn::query_detail::QueryFailure& failure) {
        if (failure.status != rgn::PathStatus::cancelled || memory.liveBytes())
            throw std::runtime_error("snapshot refusal changed cancellation or retained scratch");
    }
    std::cout << "snapshot_admission_passes=2 cancelled_prefix=1\n";
}
struct PhysicalPassWork {
    explicit PhysicalPassWork(std::span<const pair_matching::Option>) noexcept {}
    void reuseClearPairs() noexcept {}
    template <class Context, class Node>
    bool operator()(Context& context, const Node& node, std::size_t a, std::size_t b) const {
        return CbsPhysicalPairWorkEligibility{}(context, node, a, b);
    }
};
struct OwnedSnapshotPassWork : CbsSnapshotPhysicalPairWork {
    using CbsSnapshotPhysicalPairWork::CbsSnapshotPhysicalPairWork;
    // Force the generic domain to construct each prepare workspace in place.
    ~OwnedSnapshotPassWork() = default;
    OwnedSnapshotPassWork(const OwnedSnapshotPassWork&) = delete;
    OwnedSnapshotPassWork& operator=(const OwnedSnapshotPassWork&) = delete;
    OwnedSnapshotPassWork(OwnedSnapshotPassWork&&) = delete;
    OwnedSnapshotPassWork& operator=(OwnedSnapshotPassWork&&) = delete;
};
struct PassOutcome {
    std::size_t work{}, calls{}, bytes{};
};
template <class PassWork>
PassOutcome snapshotDomain() {
    difference_bounds::BoundedMemory memory(4096);
    PassOutcome outcome;
    {
        std::array<rgn::NavigationPreparedReservation, 3> agents{};
        for (auto& agent : agents) {
            agent.canWait = true;
            agent.schedule.status = rgn::PathStatus::success;
            agent.schedule.points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 2}};
        }
        std::size_t admitted{};
        const auto expand = [&] { ++outcome.work; };
        const auto earliest = [](std::size_t,
                                 std::optional<CbsOption>,
                                 std::span<const CbsFixedOccupancy>,
                                 std::optional<CbsOption> minimum,
                                 std::optional<std::size_t> = std::nullopt) { return minimum; };
        const auto conflict = [&](std::size_t, CbsOption, std::size_t, CbsOption) {
            expand();
            ++outcome.calls;
            return false;
        };
        const auto cost = [](std::size_t, CbsOption option) { return 2. + double(option.tick); };
        auto context = CbsSearchContext{agents.size(),
                                        std::size_t{128},
                                        admitted,
                                        &memory,
                                        earliest,
                                        conflict,
                                        cost,
                                        expand,
                                        [](std::span<const CbsOption>) {}};
        using Domain = ReservationCbsRelativeStorageDomain<CbsDefaultDifferenceBoundsLayout,
                                                           CbsDefaultPairMatching,
                                                           CbsDefaultRouteMaskStorage,
                                                           CbsPairEstimateSlots,
                                                           CbsWordPairHistoryFactory,
                                                           CbsDefaultMatchingRefinement,
                                                           CbsDefaultMatchingRefinementEligibility,
                                                           CbsSharedProbeRoutePairMinimum<>,
                                                           ReservationAffectedEdgeClosure,
                                                           PassWork>;
        Domain domain(rgn::motion_detail::ReservationCandidateView(agents), 16, &memory);
        typename Domain::Node node(&memory);
        node.options.resize(agents.size(), CbsOption{0, 1});
        context.assignCost(node);
        domain.initialize(context, node);
        for (std::size_t i = 0; i < 2; ++i) {
            const auto bound = domain.prepare(context, node);
            if (!bound || *bound != node.cost || node.cost != 9. || admitted)
                throw std::runtime_error("substituted pass policy changed the domain objective");
        }
    }
    if (memory.liveBytes())
        throw std::runtime_error("substituted pass policy retained domain scratch");
    outcome.bytes = memory.peak;
    return outcome;
}
inline void snapshotCompositions() {
    const auto physical = snapshotDomain<PhysicalPassWork>();
    const auto snapshot = snapshotDomain<CbsSnapshotPhysicalPairWork>();
    const auto owned = snapshotDomain<OwnedSnapshotPassWork>();
    if (physical.calls != 12 || snapshot.calls != 6 || owned.calls != snapshot.calls
        || physical.work != snapshot.work + 6 || owned.work != snapshot.work
        || physical.bytes != snapshot.bytes || owned.bytes != snapshot.bytes)
        throw std::runtime_error("domain bypassed pass-policy substitution or snapshot reset");
    std::cout << "snapshot_domain_compositions=3 repeated_prepares=6 move_only_policy=1 "
                 "snapshot_bounded_bytes="
              << sizeof(CbsSnapshotPhysicalPairWork) << '\n';
}
inline void verify() {
    optionalContacts();
    for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
        pair_matching::equivalence(disjoint_groups::Composition<disjoint_groups::Selector>{{mode}},
                                   Composition<Forwarded>{mode});
    declines();
    snapshotExtents();
    snapshotIdentities();
    snapshotPositiveAndRefused();
    snapshotAdmissions();
    snapshotCompositions();
}
} // namespace cbs_test::pair_work_eligibility
