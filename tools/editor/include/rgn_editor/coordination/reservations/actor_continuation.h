#pragma once

#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/navigation/configuration/navigation_defaults.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <span>

namespace rgn_editor {
struct ActorState;
struct ActorDefinition;
struct ActorContinuationPolicy {
    bool enabled{rgn::configuration::defaults::runtime::studioReservedExecution::enabled};
    std::size_t maximumWorkspaceBytes{
        rgn::configuration::defaults::runtime::studioReservedExecution::maximumWorkspaceBytes};
    double maximumSeconds{
        rgn::configuration::defaults::runtime::studioReservedExecution::maximumSeconds};
    [[nodiscard]] bool valid() const noexcept {
        return std::isfinite(maximumSeconds) && maximumSeconds >= 0;
    }
};
struct ActorContinuationAudit {
    rgn::MovementContinuationInfo execution;
    std::size_t appliedFrames{}, admittedBytes{}, maximumBytes{};
    bool retained{}, ledgerEnabled{};
};
/// Owner-thread adapter for ALREADY reserved, independent exact-kinematic routes.
/// Captures enabled once/idle actors, immutable configuration and stable source
/// controllers. Actions/models/repeating behavior need another execution contract.
/// advance() renews already parked occupations atomically, then requests one native
/// frame and stages complete native proposals. It changes neither physical
/// observations nor terminal flags. Renewal may
/// remain published on native refusal; no occupation is released or body moved.
///
/// frames() borrows native results until the next operation. Apply the complete
/// physical frame, then call applied() once to publish progress diagnostics and
/// acknowledge it. A failed host publication requires revoke/reset; no foreign
/// solver rollback or controller recapture is offered. Native authorization and
/// host application counters are deliberately distinct.
///
/// Serialize all operations, table/world mutation and actor publication. Source
/// actor extent, identity, bindings, route revisions and configuration stay stable;
/// the independent native controller is the only execution authority. The local
/// actor controller remains a geometry/planning source, never a second executor.
/// Read-only inspection and revoke are permitted from a synchronous support
/// callback. Reentrant advance is refused without renewing holds or revoking the
/// outer operation. Foreign exceptions revoke and propagate.
class IReservedActorContinuation {
public:
    virtual ~IReservedActorContinuation() = default;
    [[nodiscard]] virtual ActorContinuationAudit audit() const noexcept = 0;
    [[nodiscard]] virtual rgn::MovementContinuationInfo advance(std::span<ActorState> actors,
                                                                double seconds) = 0;
    [[nodiscard]] virtual std::span<const std::size_t> actorIndices() const noexcept = 0;
    [[nodiscard]] virtual std::span<const rgn::ReservedMovementStep> frames() const noexcept = 0;
    virtual void applied(std::span<ActorState> actors) noexcept = 0;
    virtual void revoke() noexcept = 0;
};
struct ActorContinuationCapture {
    rgn::MovementContinuationStatus status{rgn::MovementContinuationStatus::invalidRequest};
    std::shared_ptr<IReservedActorContinuation> value;
};
/// control is captured once by the native owner; its ledger and absolute deadline
/// are never reset on advance. New host metadata/workspaces use that same ledger;
/// existing actor, table, trace and navigation storage retains separate accounting.
[[nodiscard]] ActorContinuationCapture
captureReservedActorContinuation(std::span<const ActorState> actors,
                                 std::span<const ActorDefinition> definitions,
                                 std::shared_ptr<rgn::NavigationReservations> table,
                                 float timeStep,
                                 double goalHoldSeconds,
                                 float trackingMargin,
                                 const rgn::QueryControl& control = {});
} // namespace rgn_editor
