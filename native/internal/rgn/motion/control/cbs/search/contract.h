#pragma once

#include <rgn/motion/control/cbs/canonical_search_key.h>
#include <rgn/motion/control/reservation/departure/options.h>

#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

// Shared CBS ports and value types. Domain, search and transport consumers may
// depend on this boundary without importing search algorithms or composition.

namespace rgn::coordination_detail {
struct CbsFixedOccupancy {
    std::size_t agent{};
    motion_detail::ReservationDepartureOption option;
};
struct CbsOccupancyCheck {
    bool accepted{};
    // Only retained third-party occupancy supplies a diagnostic witness. A
    // rejected participant restriction leaves the previous diagnostic intact.
    std::optional<NavigationReservationConflict> retainedConflict;
};
// Borrow validated catalogs and synchronous services under the table read lock.
// Check retained occupants before fixed participants, skipping the candidate's
// own restriction. Accepted checks have no witness. Rejections are certified by
// the supplied charged trajectory oracle; control/allocation failures propagate.
// No metrics, publication, input mutation or retained callbacks belong to check.
template <class Oracle>
concept CbsOccupancyOracle = requires(const Oracle& oracle,
                                      std::size_t agent,
                                      motion_detail::ReservationDepartureOption option,
                                      std::span<const CbsFixedOccupancy> restrictions) {
    { oracle.check(agent, option, restrictions) } -> std::same_as<CbsOccupancyCheck>;
};

// Synchronous acceptance over admitted catalogs and borrowed fixed occupancy.
// False certifies rejection; exceptions propagate without acceptance. The
// consumer owns diagnostics, work charges and the lifetime of these services.
template <class Accept>
concept CbsDepartureAcceptance = requires(const Accept& accept,
                                          std::size_t agent,
                                          motion_detail::ReservationDepartureOption option,
                                          std::span<const CbsFixedOccupancy> fixed) {
    { accept(agent, option, fixed) } -> std::same_as<bool>;
};

// Return the first accepted option in canonical arrival/route/tick order, after
// the strict exclusion and at/after the inclusive minimum. Inputs are validated
// catalog indices and a positive finite quantum; work/control exceptions escape.
// No option means the admitted finite domain is exhausted. Borrow synchronously;
// neither search nodes nor publication belong to this low-level service.
template <class Oracle>
concept CbsDepartureOracle =
    requires(const Oracle& oracle,
             std::size_t agent,
             std::optional<motion_detail::ReservationDepartureOption> option,
             std::span<const CbsFixedOccupancy> fixed) {
        {
            oracle(agent, option, fixed, option)
        } -> std::same_as<std::optional<motion_detail::ReservationDepartureOption>>;
    };

// The relative domain also requires restricting enumeration to one route.
// Keep this stronger capability separate from ordinary-domain substitution.
template <class Oracle>
concept CbsRoutedDepartureOracle =
    CbsDepartureOracle<Oracle>
    && requires(const Oracle& oracle,
                std::size_t agent,
                std::optional<motion_detail::ReservationDepartureOption> option,
                std::span<const CbsFixedOccupancy> fixed,
                std::optional<std::size_t> route) {
           {
               oracle(agent, option, fixed, option, route)
           } -> std::same_as<std::optional<motion_detail::ReservationDepartureOption>>;
       };

// Borrowed synchronous work admission. Each completed call admits one unit;
// refusal/control/host exceptions do not admit it. Already admitted work is
// retained across domain restarts. No search allocation or publication here.
template <class Admission>
concept CbsWorkAdmission = requires(const Admission& admission) {
    { admission() } -> std::same_as<void>;
};

// Finite nonnegative physical arrival cost in seconds for an admitted option,
// measured from the captured clock. Exceptions reject the objective. A shared
// horizon/goal hold is not travel cost; no charge or input mutation belongs here.
template <class Objective>
concept CbsArrivalObjective = requires(const Objective& objective,
                                       std::size_t agent,
                                       motion_detail::ReservationDepartureOption option) {
    { objective(agent, option) } -> std::same_as<double>;
};

// Validate an admitted complete node before conflict selection. Options cover
// the borrowed participants and use validated route indices. Exceptions reject
// the node; this boundary owns no frontier, work charges or diagnostics.
template <class Admission>
concept CbsNodeAdmission =
    requires(const Admission& admission,
             std::span<const motion_detail::ReservationDepartureOption> options) {
        { admission(options) } -> std::same_as<void>;
    };

// Option-level pair existence certificate: true/an engaged contact means a real
// collision; false/absence certifies both complete admitted trajectories clear.
// The relative domain returns existence only, ordinary geometry a contact time.
// This search port never consumes the time. Charges/diagnostics remain in the service.
template <class Oracle>
concept CbsPairConflictOracle = requires(const Oracle& oracle,
                                         std::size_t a,
                                         std::size_t b,
                                         motion_detail::ReservationDepartureOption first,
                                         motion_detail::ReservationDepartureOption second) {
    requires std::same_as<decltype(oracle(a, first, b, second)), bool>
                 || std::same_as<decltype(oracle(a, first, b, second)), std::optional<double>>;
};

struct CbsConflict {
    std::size_t first{}, second{};
    bool operator==(const CbsConflict&) const = default;
};
// Complete paid pair assessment. Absence and count zero certify a goal; a
// positive count has one certified selected pair. Immutable options permit
// retaining this value until selection, without retaining geometry callbacks.
struct CbsConflictAssessment {
    std::optional<CbsConflict> conflict;
    std::size_t count{};
};
struct CbsNodeObservation {
    CbsConflictAssessment assessment;
    double cost{}, lowerBound{};
};
// The options are borrowed for this call and cover context.count participants. A selector
// returns a pair with first < second whose conflict is certified by context.conflict, or
// no pair only after establishing that every pair is conflict-free. Oracle calls retain
// the context's work, cancellation and witness accounting; never approximate a certificate.
// Selection does not mutate options, domain constraints, objective or the search frontier.
// Static composition permits inlining the policy and oracle without callback allocations.
template <class Selector, class Context>
concept ReservationCbsConflictSelector =
    requires(const Selector& selector,
             Context& context,
             std::span<const motion_detail::ReservationDepartureOption> options) {
        { selector.select(context, options) } -> std::same_as<std::optional<CbsConflict>>;
    };
template <class Selector, class Context>
concept CbsCompleteConflictSelector =
    ReservationCbsConflictSelector<Selector, Context>
    && requires(const Selector& selector,
                Context& context,
                std::span<const motion_detail::ReservationDepartureOption> options) {
           { selector.assess(context, options) } -> std::same_as<CbsConflictAssessment>;
       };

using CbsOption = motion_detail::ReservationDepartureOption;
// Constraints belong to the selected domain; the search only compares immutable
// keys.
template <class State>
struct CbsSearchNode : CbsCanonicalSearchKey<State, CbsOption> {
    using CanonicalKey = CbsCanonicalSearchKey<State, CbsOption>;
    explicit CbsSearchNode(std::pmr::memory_resource* memory) : CanonicalKey(memory) {}
    double cost{}, lowerBound{};
    std::size_t serial{};
};
enum class CbsBranchStatus {
    deadEnd,
    children,
    restartGeneral
};
template <class Node>
struct CbsBranches {
    CbsBranchStatus status{CbsBranchStatus::deadEnd};
    std::array<std::shared_ptr<Node>, 2> children;
    void add(std::shared_ptr<Node> child) {
        assert(child && !children[1] && "CBS partitions have at most two children");
        children[children[0] ? 1 : 0] = std::move(child);
        status = CbsBranchStatus::children;
    }
};

// The domain prepares only unadmitted nodes and may strictly shrink route masks
// using complete exclusion proofs. Unknown evidence keeps every possible route.
// Keys/options are frozen on admission; preparation preserves all feasible
// leaves, returns an admissible estimate, and equals the actual cost on
// conflict-free leaves. Splits are disjoint exhaustive subsets of the parent's
// feasible set; restartGeneral starts a fresh domain instead. Search may
// inherit an admissible ancestor floor before insertion. Such priorities can
// differ by path, but canonical State+options still have the same descendants.
// Retaining one representative preserves their feasible leaves; admissible
// immutable priorities and exact goal costs permit stopping at the first goal
// without reopening.
template <class Domain, class Context>
concept ReservationCbsDomain =
    requires(Domain& domain, Context& context, CbsSearchNode<typename Domain::State>& node) {
        { domain.initialize(context, node) } -> std::same_as<void>;
        { domain.prepare(context, node) } -> std::same_as<std::optional<double>>;
        {
            domain.split(context, node, std::size_t{}, std::size_t{})
        } -> std::same_as<CbsBranches<CbsSearchNode<typename Domain::State>>>;
    };
enum class CbsSearchStatus {
    exhausted,
    success,
    restartGeneral
};
struct CbsSearchResult {
    explicit CbsSearchResult(std::pmr::memory_resource* memory) : options(memory) {}
    CbsSearchStatus status{CbsSearchStatus::exhausted};
    std::pmr::vector<CbsOption> options;
    double cost{};
};

// Behavior contract over the shared domain/context/selector/retention services.
// Inputs and factor are validated by common composition. The strategy owns
// queue ordering and its objective guarantee, never preparation or publication.
template <class Strategy, class Context, class Domain, class Selector, class Retention>
concept CbsSearchStrategy = requires(Context& context,
                                     Domain& domain,
                                     const Selector& selector,
                                     const Retention& retention,
                                     double factor) {
    {
        Strategy::run(context, domain, selector, retention, factor)
    } -> std::same_as<CbsSearchResult>;
};

// Synchronous search over one freshly composed domain. The operation borrows
// its configured selector/strategy; context owns the shared accounting and PMR.
// Returned options own their storage. Control/allocation failures propagate,
// and neither the operation nor the domain may escape the query's lifetime.
template <class Operation, class Context, class Domain>
concept CbsDomainSearchOperation =
    requires(const Operation& operation, Context& context, Domain& domain) {
        { operation(context, domain) } -> std::same_as<CbsSearchResult>;
    };
// Search lifecycle separates deferred selection from evaluated insertion.
// Enqueue borrows services synchronously and transfers a node to the frontier;
// conflict returns a certified pair/goal; expanded records only already paid
// child observations before retention. No accounting reset or key mutation.
template <class Lifecycle, class Context, class Frontier, class Node, class Selector>
concept CbsSearchLifecycle = requires(const Lifecycle& lifecycle,
                                      Context& context,
                                      Frontier& frontier,
                                      std::shared_ptr<Node> node,
                                      const Selector& selector) {
    { lifecycle.enqueue(context, frontier, std::move(node), selector) } -> std::same_as<void>;
    {
        lifecycle.conflict(context, frontier, node, selector)
    } -> std::same_as<std::optional<CbsConflict>>;
    { lifecycle.expanded(frontier) } -> std::same_as<void>;
};

// Compose supported domains and query-local representations, with explicit
// fallback only on restartGeneral. Preserve the input's finite feasible set,
// objective and shared work/node admissions; release relative scratch before
// fallback. Refusal/exception never invokes another domain or publishes output.
template <class Composition,
          class Input,
          class Context,
          class Witness,
          class Expand,
          class Enrich,
          class Search>
concept CbsDomainComposition = requires(const Composition& composition,
                                        const Input& input,
                                        Context& context,
                                        const Witness& witness,
                                        const Expand& expand,
                                        const Enrich& enrich,
                                        const Search& search) {
    {
        composition.run(input, context, witness, expand, enrich, search)
    } -> std::same_as<CbsSearchResult>;
};
} // namespace rgn::coordination_detail
