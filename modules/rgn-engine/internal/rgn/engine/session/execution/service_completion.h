#pragma once

#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace rgn::engine_detail {
struct ServiceUpdate;
enum class ServiceCompletionStatus {
    accepted,
    unavailable,
    wrongOwner,
    consumed,
    stalePublication,
    unsupportedContext,
    invalidObservation,
    unsettled,
    incompleteRoute,
    staleRoute,
    supportRejected,
    reservationRejected
};
// Fixed owned facts of ONE admitted model proposal, not host application or a
// hold promise. Private receipt construction binds these facts to their owner.
struct ServiceCompletionEvidence {
    NavigationAgentHandle agent;
    NavigationMoveRequestId request{};
    std::uint64_t generation{};
    std::size_t segment{};
    NavigationDrivenState source, expected;
    std::optional<NavigationReservationExecution> reservation;
    double reservationSeconds{};
    float interval{};
};
// One-shot borrowed-owner receipt. The Service implementation must outlive this
// object; moving its facade preserves implementation identity, replacement or
// destruction while a receipt is retained is forbidden. Agent removal is safe:
// its generational handle refuses. Not copyable/movable, no own allocation.
// Host calls acknowledge ONLY after successful actual application and a fresh
// matching observation under its physical contract, before another native update
// or reservation clock advance. Native cannot verify an external World's truth.
// Refusal consumes the claim without retry/refund; wrong owner preserves it.
// Captures/request/route/reservation changes revoke publication identity. Neither
// success nor destruction commands/holds a body or releases/renews occupancy.
class ServiceMovementCompletion final {
public:
    ServiceMovementCompletion() = default;
    ~ServiceMovementCompletion() = default;
    ServiceMovementCompletion(const ServiceMovementCompletion&) = delete;
    ServiceMovementCompletion& operator=(const ServiceMovementCompletion&) = delete;
    ServiceMovementCompletion(ServiceMovementCompletion&&) = delete;
    ServiceMovementCompletion& operator=(ServiceMovementCompletion&&) = delete;
    explicit operator bool() const noexcept {
        return owner_ && !consumed_;
    }

private:
    friend struct ServiceUpdate;
    void clear() noexcept {
        owner_ = nullptr;
        consumed_ = false;
        evidence_ = {};
    }
    const void* owner_{};
    bool consumed_{};
    ServiceCompletionEvidence evidence_;
};
// Borrowed inputs for ONE serialized Service admission; none escapes the call.
// Native validates its receipt/observation contract, never an external World's truth.
struct ServiceMovementCompletionClaim {
    ServiceMovementCompletion& completion;
    const NavigationDrivenState& observed;
};
enum class ServiceCompletionBatchStatus {
    accepted,
    invalidRequest,
    duplicateAgent,
    resourceRefused,
    memberRefused
};
struct ServiceCompletionBatchResult {
    ServiceCompletionBatchStatus status{ServiceCompletionBatchStatus::invalidRequest};
    std::optional<std::size_t> member;
    ServiceCompletionStatus cause{ServiceCompletionStatus::unavailable};
    // Structural/resource refusal before claims preserves them; once claimed,
    // failure/exception consumes ALL, without implicit retry or credit refund.
    bool claimed{};
};
struct ServiceMovementAcknowledgement {
    ServiceCompletionStatus status{ServiceCompletionStatus::unavailable};
    NavigationServiceOutput output;
    std::optional<NavigationReservationConflict> reservation;
};
} // namespace rgn::engine_detail
