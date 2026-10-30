#pragma once
#include <rgn/world/geometry/trajectory_constraint.h>

#include <optional>

namespace rgn {
/// Computational producer of an applicable full-body proposal. Independent of
/// completion, model work and terrain provenance; never an actuator command,
/// capability, collision certificate, physical observation or execution grant.
enum class NavigationDrivenStepOrigin {
    model,
    hostParking,
    reservedHold,
    actionPrediction,
    observedActionAcknowledgement
};

/// Facts returned synchronously with one applicable Service/Engine proposal.
/// The owning producer supplies origin; constraint identifies the prepared
/// segment under the existing terrain contract and may be absent. Neither fact
/// certifies host contacts or physical actuation. Observed acknowledgement is
/// consumption of fresh host state, never permission to replay a prediction.
/// The caller owns the optional output, resets it between observations and must
/// not share it across concurrent calls. No owner retains the output reference.
/// Receipt overloads clear it before validation/callbacks; refusal or exception
/// leaves it absent, without refunding work. Engine publishes only after final
/// request/traffic/frame gates. Candidates do not mutate a host body; existing
/// host collision/actuation/acknowledgement contracts remain mandatory.
/// Fixed-size metadata uses O(1) time and stack without allocation or retained
/// agent state. Model fitting, queries, callbacks, rollback and host application
/// retain their owners and costs; no performance improvement is claimed.
struct NavigationDrivenStepReceipt {
    NavigationDrivenStepOrigin origin;
    std::optional<TrajectoryConstraintStamp> constraint;
};
} // namespace rgn
