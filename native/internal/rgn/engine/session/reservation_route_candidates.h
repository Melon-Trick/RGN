#pragma once

#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/reservation_route_occupancy.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <optional>
#include <span>

namespace rgn::engine_detail {
[[nodiscard]] std::optional<QueryOptions>
spatialReservationRouteCandidate(const MotionPlan& plan,
                                 const QueryOptions& original,
                                 std::size_t candidate,
                                 const NavigationReservationRouteCatalogSettings& settings);

/// Borrowed synchronous candidate context. No scene identities or provider mutation.
/// The optional occupancy capture is owned by the transaction and reused by spatial candidates.
struct ReservationRouteCandidateContext {
    const MotionPlan& plan;
    const QueryOptions& original;
    std::span<const ReservationRouteOccupant> occupants;
    std::size_t self{}, option{};
    const NavigationReservationRouteCatalogSettings& settings;
    float margin{};
    RetainedMemoryBudget& budget;
    const RetainedMemoryBudget* shared{};
    std::optional<QueryOptions>& occupancy;
};
struct ReservationRouteCandidateResult {
    PathStatus status{PathStatus::invalidRequest};
    std::optional<QueryOptions> query;
    /// A certified geometric subset of the original arrival region, not a new user setting.
    /// Fine routing and physical CBS must still validate it before atomic publication.
    std::optional<NavigationReservationDestination> arrival;
};
/// Closed geometric containment check shared by proposals and projected fine-route admission.
[[nodiscard]] bool
reservationArrivalSubsetFits(const NavigationReservationDestination& region,
                             const NavigationReservationDestination& subset) noexcept;
/// Build an initial controller under the supplied execution subset precision. The public
/// configuration is borrowed unchanged; subset precision must not exceed its arrival tolerance.
/// This shared native owner performs the configuration-to-execution adaptation for consumers.
[[nodiscard]] std::optional<MovementController>
makeReservationRouteController(const MotionPlan& plan,
                               const NavigationAgentProfile& agent,
                               const MovementControllerSettings& settings,
                               std::optional<float> arrivalPrecision = std::nullopt);
using ReservationRouteStrategy =
    ReservationRouteCandidateResult (*)(const ReservationRouteCandidateContext&);
/// Central immutable strategy composition. noPath means this finite candidate is unavailable;
/// invalidRequest explicitly refuses unsupported capabilities. Neither result changes live state.
[[nodiscard]] ReservationRouteCandidateResult
prepareReservationRouteCandidate(const ReservationRouteCandidateContext& context);
[[nodiscard]] ReservationRouteCandidateResult
spatialReservationRouteCandidate(const ReservationRouteCandidateContext& context);
[[nodiscard]] ReservationRouteCandidateResult
arrivalReservationRouteCandidate(const ReservationRouteCandidateContext& context);
} // namespace rgn::engine_detail
