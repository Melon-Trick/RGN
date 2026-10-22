#pragma once

#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/navigation/configuration/navigation_defaults.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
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
/// Cumulative preparation work, including refused attempts; not runtime frames.
/// These counters consume an explicit total cohort grant, never create one.
struct CohortPreparationWork {
    std::size_t physicalSteps{}, orders{}, certificateChecks{};
    bool operator==(const CohortPreparationWork&) const = default;
};
struct RestedActorContinuation {
    rgn::MovementContinuationStatus status{rgn::MovementContinuationStatus::unsupportedCapability};
    const rgn::QueryControl* control{};
    CohortPreparationWork spent;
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
    // Preserve the stateless interface's existing value semantics. Concrete
    // implementations define ownership of their retained execution state.
    IReservedActorContinuation() = default;
    IReservedActorContinuation(const IReservedActorContinuation&) = default;
    IReservedActorContinuation& operator=(const IReservedActorContinuation&) = default;
    IReservedActorContinuation(IReservedActorContinuation&&) = default;
    IReservedActorContinuation& operator=(IReservedActorContinuation&&) = default;
    virtual ~IReservedActorContinuation() = default;
    [[nodiscard]] virtual ActorContinuationAudit audit() const noexcept = 0;
    [[nodiscard]] virtual rgn::MovementContinuationInfo advance(std::span<ActorState> actors,
                                                                double seconds) = 0;
    [[nodiscard]] virtual std::span<const std::size_t> actorIndices() const noexcept = 0;
    [[nodiscard]] virtual std::span<const rgn::ReservedMovementStep> frames() const noexcept = 0;
    virtual void applied(std::span<ActorState> actors) noexcept = 0;
    virtual void revoke() noexcept = 0;
    /// Optional explicit replacement capability. Ready requires quiescent, fully
    /// applied exact rest matching native expected observations, bindings and
    /// clock. Ordinary tracking/legacy owners are unsupported. Read-only, no
    /// oracle/allocation/reclamation. Retain this owner while borrowing control;
    /// never replace its ledger, absolute deadline or cancellation signals.
    [[nodiscard]] virtual RestedActorContinuation restedHandoff(std::span<const ActorState>,
                                                                double) const noexcept {
        return {};
    }
    /// Monotonic debit on the same owner, even if preparation/publication fails.
    /// Caller serializes it; never use from callbacks. Overflow disables future
    /// replacement. Unknown exception work must debit the full admitted limits.
    [[nodiscard]] virtual bool debitHandoff(CohortPreparationWork) noexcept {
        return false;
    }
};
struct ActorContinuationCapture {
    rgn::MovementContinuationStatus status{rgn::MovementContinuationStatus::invalidRequest};
    std::shared_ptr<IReservedActorContinuation> value;
};
/// Private staging input, borrowed synchronously during capture. Entries use
/// strictly increasing actor indices within actorCount; each native member has
/// its future binding, complete initial observation and future intention revision.
/// No live ActorState or controller must be replaced to construct this input.
struct PreparedActorContinuationMember {
    std::size_t actorIndex{};
    rgn::ReservedMovementMember movement;
    /// Optional padding for a fixed (null-controller) member's renewed hold.
    /// Omission preserves the explicit group margin. The table must already use
    /// this same padding. Zero denotes exact fixed occupation, not relaxed
    /// observation checks; native full-state identity remains mandatory.
    std::optional<float> fixedHoldMargin;
};
/// Capture an execution owner BEFORE host publication. The supplied table is
/// already populated (it may still be private); every binding uses that table.
/// All values/controllers/controls are copied before any source callback, and
/// no borrowed staging record survives this call. The caller still owns scene
/// capability/read-set checks and must atomically install matching bindings,
/// initial observations, revisions, support controllers and complete reservedPoints
/// buffers before first advance. Host terminal/behavior state must match each
/// controlled/fixed member; fixed members need at least two retained point slots.
/// Refusal/exception publishes nothing. Actions/models require a separate host
/// contract. This operation never changes an actor or publishes a reservation.
[[nodiscard]] ActorContinuationCapture capturePreparedReservedActorContinuation(
    std::span<const PreparedActorContinuationMember> members,
    std::size_t actorCount,
    std::shared_ptr<rgn::NavigationReservations> table,
    float timeStep,
    double goalHoldSeconds,
    float trackingMargin,
    const rgn::QueryControl& control = {},
    std::optional<CohortPreparationWork> handoff = std::nullopt);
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
