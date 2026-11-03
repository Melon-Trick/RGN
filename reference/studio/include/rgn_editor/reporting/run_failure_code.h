#pragma once
#include <string>
#include <string_view>

namespace rgn_editor {
// Built-in report causes. Numeric values are private: the wire format uses names.
enum class RunFailureKind {
    unknown,
    actionAcknowledgement,
    actionBudget,
    actionClockInvalid,
    actionExecutionFailed,
    actionInvalid,
    actionLimits,
    actionMissing,
    actionObstructed,
    actionPlanInvalid,
    actionReservationDeviation,
    actionStepInvalid,
    actionTakeoffMismatch,
    actionWaitUnsupported,
    actorCollision,
    actorFramePublicationRefused,
    capabilityDenied,
    capabilityProjection,
    domainDenied,
    drivenActionExecutionFailed,
    dynamicsActionUnsupported,
    dynamicsStepFailed,
    dynamicsUnavailable,
    formationCollision,
    formationSlotProjection,
    invalidCommand,
    nonFiniteState,
    partialRoute,
    physicalAvoidanceRefused,
    physicalIntentRefused,
    reservationCatalogFailed,
    reservationExecutorUnsupported,
    reservationInitialOverlap,
    reservationOccupiedGoal,
    reservationPreviewFailed,
    reservationRecoveryDisabled,
    reservationRecoveryFailed,
    reservationScheduleFailed,
    routeBudgetExceeded,
    routeUnavailable,
    stalled,
    supportExit,
    terrainCollision,
    count
};
// One owner for cause and stable diagnostic identity; they cannot drift independently.
// Unknown host/action identities retain their exact text and refuse stall continuation.
class RunFailureCode {
public:
    RunFailureCode() = default;
    RunFailureCode(RunFailureKind kind);
    [[nodiscard]] static RunFailureCode fromExternal(std::string name);
    [[nodiscard]] RunFailureKind kind() const noexcept;
    [[nodiscard]] bool is(RunFailureKind kind) const noexcept;
    // The view borrows this value, just like the previous string-backed code.
    [[nodiscard]] std::string_view name() const noexcept;

private:
    std::string name_;
};
} // namespace rgn_editor
