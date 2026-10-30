#pragma once
#include <rgn/motion/control/reservation/departure/options.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::coordination_detail {
// Completeness refers to the uncapped relaxation kernel, not a physically feasible optimum.
// Scalar partial certificates bound that kernel from below; mask cutoffs bound its minimum
// from above and are reusable only for a nonpositive impact. Their identities stay distinct.
struct CbsPairEstimate {
    std::optional<double> cost;
    bool exact{true};
};
struct CbsPairMinimumProbe {
    std::optional<CbsPairEstimate> minimum, scalar;
};
enum class CbsPairEstimateKind : std::uint8_t {
    empty,
    route,
    mask,
    maskNoPath,
    maskPartial,
    maskNoPathPartial
};
using CbsPairEstimateKey = std::array<std::uint64_t, 6>;
struct CbsRoutePairQuery {
    std::size_t a, b;
    std::uint64_t firstRoutes, secondRoutes;
    std::size_t firstTick, secondTick;
};
// Nonempty masks describe one immutable domain snapshot. An ambiguous side has tick zero;
// a singleton may carry its propagated minimum. Costs include arrival time in shared units.
// Storage has a fixed capacity after admission, returns copies and retains no callbacks.
// A probe charges cancellation/work before capacity or allocation; writes consume no read.
template <class Oracle>
concept CbsPairEstimateOracle = requires(const Oracle& oracle,
                                         motion_detail::ReservationDepartureOption a,
                                         motion_detail::ReservationDepartureOption b,
                                         double ceiling) {
    { oracle(a, b, ceiling) } -> std::same_as<std::optional<double>>;
};
// First oracle consumes the scalar result of the already charged first-slot read.
// It may calculate/store on a miss, but must not reread that slot. Same snapshot and key.
template <class Oracle>
concept CbsPrimedPairEstimateOracle = requires(const Oracle& oracle,
                                               motion_detail::ReservationDepartureOption a,
                                               motion_detail::ReservationDepartureOption b,
                                               double ceiling,
                                               std::optional<CbsPairEstimate> cached) {
    { oracle(a, b, ceiling, cached) } -> std::same_as<CbsPairEstimate>;
};
// Scalar writes use route identities; aggregate publication uses rememberMinimum with
// both certificates. A primed scalar result may be consumed only for the probed query.
template <class Storage>
concept CbsPairEstimateStorage = requires(Storage& storage,
                                          CbsPairEstimateKey key,
                                          CbsPairEstimateKind kind,
                                          std::size_t hash,
                                          std::size_t cap,
                                          CbsPairEstimate value) {
    {
        storage.lookup(key, kind, hash, cap, [] {})
    } -> std::same_as<std::optional<CbsPairEstimate>>;
    { storage.remember(key, kind, hash, value) } -> std::same_as<void>;
};
template <class Storage>
concept CbsPairMinimumProbeStorage =
    CbsPairEstimateStorage<Storage>
    && requires(Storage& s, CbsPairEstimateKey key, std::size_t hash, std::size_t maximum) {
           {
               s.probe(key, key, hash, maximum, [] {})
           } -> std::same_as<CbsPairMinimumProbe>;
           {
               s.rememberMinimum(key, hash, CbsPairEstimate{}, CbsPairEstimate{})
           } -> std::same_as<void>;
       };
template <class Strategy, class Context, class Storage, class Oracle, class First>
// Composition owns the strategy for the synchronous domain lifetime. Invocation
// is const; move-only state is allowed. All query/oracle/storage ports are borrowed
// only for the call. Substitutions preserve paid reads, errors, units and priming.
concept CbsRoutePairMinimumStrategy = requires(const Strategy& strategy,
                                               Context& context,
                                               const CbsRoutePairQuery& query,
                                               double current,
                                               Storage& storage,
                                               const Oracle& oracle,
                                               const First& first) {
    {
        strategy(context, query, current, storage, oracle, first)
    } -> std::same_as<std::optional<double>>;
};
} // namespace rgn::coordination_detail
