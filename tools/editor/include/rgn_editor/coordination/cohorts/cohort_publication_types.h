#pragma once

#include <rgn/motion/control/movement_preparation.h>

#include <cstddef>
#include <memory>

#include <rgn_editor/coordination/reservations/actor_continuation.h>

namespace rgn_editor {
struct ActorCohortPublicationInfo {
    rgn::MovementPreparationStatus status{rgn::MovementPreparationStatus::invalidRequest};
    rgn::MovementContinuationStatus execution{rgn::MovementContinuationStatus::invalidRequest};
    rgn::NavigationReservationConflict reservation{rgn::ReservationStatus::invalidRequest};
    std::size_t hostMirrorBytes{};
    bool published{};
    bool deadlineEnabled{};
};
/// Both owners must be installed before retiring the preparation transaction.
struct PublishedActorCohort {
    std::shared_ptr<rgn::NavigationReservations> table;
    std::shared_ptr<IReservedActorContinuation> execution;
    [[nodiscard]] explicit operator bool() const noexcept {
        return table && execution;
    }
};
} // namespace rgn_editor
