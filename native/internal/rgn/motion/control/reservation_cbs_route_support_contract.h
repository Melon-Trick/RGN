#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <concepts>
#include <cstdint>
namespace rgn::coordination_detail {
struct CbsSupportedRouteMasks {
    std::uint64_t first, second;
};
// Synchronous certificates concern one immutable pair snapshot, complete
// allowed route masks and zero departure floors. Exact absent cost excludes a
// route pair throughout the admitted window; partial/unknown results never
// exclude it. Reduction preserves all feasible assignments but does not certify
// feasibility. No callback, geometry, allocator or snapshot is retained; fixed
// bounded storage. Route identities are in [0,63]; masks are nonempty before
// reduction. Evidence is borrowed only during one pair call and never applied
// to another snapshot.
template <class Strategy>
concept CbsCompleteRouteSupportStrategy = requires(Strategy& strategy,
                                                   motion_detail::ReservationDepartureOption first,
                                                   motion_detail::ReservationDepartureOption second,
                                                   CbsPairEstimate value,
                                                   std::uint64_t a,
                                                   std::uint64_t b) {
    { strategy.record(first, second, value) } -> std::same_as<void>;
    { strategy.reduce(a, b) } -> std::same_as<CbsSupportedRouteMasks>;
};
enum class CbsRouteNormalizationStatus {
    unchanged,
    changed,
    infeasible
};
// Consumers normalize only unadmitted mutable nodes. A changed result strictly
// shrinks at least one mask, preserves all feasible assignments and recomputes
// the shared objective. Refusal/exception leaves no admitted or published node.
template <class Policy, class Context, class Node>
concept CbsRouteSupportNormalizer = requires(const Policy& policy,
                                             Context& context,
                                             Node& node,
                                             std::size_t a,
                                             std::size_t b,
                                             CbsSupportedRouteMasks masks) {
    { policy(context, node, a, b, masks) } -> std::same_as<CbsRouteNormalizationStatus>;
};
} // namespace rgn::coordination_detail
