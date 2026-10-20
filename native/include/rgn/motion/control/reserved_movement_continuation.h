#pragma once

#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace rgn {
namespace motion_detail {
struct MovementContinuationAccess;
}
enum class MovementContinuationStatus : std::uint32_t {
    ready,
    success,
    invalidRequest,
    unsupportedCapability,
    stale,
    cancelled,
    timedOut,
    budgetExceeded,
    rejected,
    revoked
};
/// Borrowed during capture. A null controller promises exact stationary occupation.
/// revision identifies the host intention, independently of the reservation generation.
struct ReservedMovementMember {
    const MovementController* controller{};
    NavigationReservationExecution execution;
    MovementState initial;
    std::uint64_t revision{};
};
struct ReservedMovementObservation {
    std::uint64_t identity{}, revision{};
    MovementState state;
};
struct ReservedMovementStep {
    std::uint64_t identity{};
    bool controlled{}, waiting{};
    MovementCommand movement;
    MovementState next;
};
struct MovementContinuationInfo {
    MovementContinuationStatus status{MovementContinuationStatus::invalidRequest};
    NavigationReservationConflict reservation{ReservationStatus::invalidRequest};
    std::uint64_t identity{};
    std::size_t members{}, controlled{}, steps{};
    double nextSeconds{};
    bool active{};
};
/// Owned exact-kinematic execution of ALREADY published independent schedules.
/// Captures private controllers, observations, bindings and execution controls. Copies
/// share one cursor/revocation state; serialize all aliases and table/world mutations.
/// All members use one table and generation. The host advances its absolute clock
/// before each call and applies every returned controlled command/next state together.
/// The binary64 absolute clock must represent each full timeStep without gaps;
/// loss of that capability is refused explicitly rather than widened by an epsilon.
/// Observations must equal the previously authorized full states bit for bit. This
/// deliberately stronger host contract introduces no tolerance or retiming policy.
/// Null-controller members remain at their promised rest and are checked every step.
/// All other physical participants must independently follow their accepted reservations.
///
/// A refused step publishes no output and restores ALL controller progress. Stale
/// observations/bindings, interruption, rejected movement or foreign exceptions revoke
/// the continuation; malformed caller arrays may be corrected at the same clock.
/// No refusal brakes, teleports, releases an occupation, replans or authorizes motion.
/// The host must recover safely before moving again, including existing momentum.
/// revoke() is permitted from a synchronous callback; destruction/reentrant step are not.
/// Oracle snapshots must satisfy their immutable/stable support contracts throughout.
///
/// No ordering, scheduling, search, forecast or table publication occurs here. Actions,
/// composite plans, models and query observers are unsupported. The optional ledger
/// admits ALL new owner metadata/workspaces, identifiers and control-signal arrays;
/// preexisting shared table/plan/support storage and foreign callbacks retain their
/// own contracts. The retained absolute deadline/signals never reset between steps.
class ReservedMovementContinuation final {
public:
    ReservedMovementContinuation() = default;
    [[nodiscard]] static ReservedMovementContinuation
    capture(std::span<const ReservedMovementMember>, float timeStep, const QueryControl& = {});
    [[nodiscard]] MovementContinuationInfo info() const noexcept;
    /// Arbitrary observation order is accepted. Output follows captured member order.
    /// Insufficient output capacity leaves both output and continuation unchanged.
    [[nodiscard]] MovementContinuationInfo step(std::span<const ReservedMovementObservation>,
                                                std::span<ReservedMovementStep> output);
    void revoke() noexcept;

private:
    struct Implementation;
    std::shared_ptr<Implementation> implementation_;
    MovementContinuationInfo failure_;
    friend struct motion_detail::MovementContinuationAccess;
};
} // namespace rgn
