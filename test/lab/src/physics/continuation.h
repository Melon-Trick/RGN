#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>

#include "context.h"

namespace rgn::test_lab::physics_detail {
enum class PhysicsContinuationFailure {
    none,
    invalidInput,
    replay,
    dynamics,
    support,
    terminal
};

// Consumer-sized static boundary: the owning domain checks actual consecutive
// observations and their backward acceleration, then the final resting region.
// A policy may accumulate diagnostic facts but must not mutate/reenter the branch
// or live source. All borrowed configuration/support outlives this synchronous call.
template <class Policy>
concept PhysicsContinuationPolicy = requires(Policy& policy,
                                             const PhysicsState& before,
                                             Vec3 acceleration,
                                             const PhysicsState& after,
                                             float interval) {
    {
        policy.step(before, acceleration, after, interval)
    } -> std::same_as<PhysicsContinuationFailure>;
    { policy.terminal(after, acceleration) } -> std::same_as<PhysicsContinuationFailure>;
};

// Closed-source forecast facts, NEVER an application or live-source permission.
// Caller binds source/clock to its captured attempt, retains command inputs and
// resources, and revalidates that attempt before any separately authorized apply.
// The first actual receipt survives later rejection, including failed physics.
// The last receipt is factual even when its observation cannot be certified.
struct PhysicsContinuationCertificate {
    PhysicsBranchReplayResult replay{0, PhysicsBranchFailure::none, false};
    PhysicsContinuationFailure failure{PhysicsContinuationFailure::invalidInput};
    std::optional<PhysicsStepResult> first;
    std::optional<PhysicsStepResult> last;
    Vec3 finalAcceleration{};
    [[nodiscard]] bool accepted() const noexcept {
        return replay.succeeded && failure == PhysicsContinuationFailure::none;
    }
};

// Compose the existing replay with a domain's certificate; no actuator selection,
// clipping, parking, cursor mutation or live-world advance. N>0 and finite source,
// acceleration/positive interval are mandatory. The first geometric/dynamic refusal
// is retained while the bounded replay collects the rest of the proposed sequence;
// a backend/work refusal stops through the existing replay and remains separately
// available. No terminal check on partial/failed physics or a rejected prefix.
// Exceptions propagate with their actual charged work; no retry/reset/refund.
// For N controls: O(N) orchestration, O(1) auxiliary/retained value storage; no own
// allocation. Backend restart/step, command/policy callbacks, allocations, diagnostics
// and reclamation keep their own costs. Extraction only, no speedup claimed.
template <PhysicsBranchReplay Branch, class ControlAt, PhysicsContinuationPolicy Policy>
[[nodiscard]] PhysicsContinuationCertificate certifyPhysicsContinuation(Branch& branch,
                                                                        const PhysicsState& source,
                                                                        Vec3 sourceAcceleration,
                                                                        std::size_t count,
                                                                        float interval,
                                                                        const ControlAt& controlAt,
                                                                        Policy& policy) {
    PhysicsContinuationCertificate result;
    if (count == 0 || !source.finite() || !sourceAcceleration.finite() || !std::isfinite(interval)
        || interval <= 0)
        return result;
    result.failure = PhysicsContinuationFailure::none;
    auto previous = source;
    auto acceleration = sourceAcceleration;
    result.replay = replayPhysicsBranch(
        branch, count, interval, controlAt, [&](std::size_t, const PhysicsStepResult& receipt) {
            if (!result.first)
                result.first = receipt;
            result.last = receipt;
            if (!receipt.succeeded() || !receipt.observation.finite()) {
                if (result.failure == PhysicsContinuationFailure::none)
                    result.failure = PhysicsContinuationFailure::replay;
                return;
            }
            const auto checked = policy.step(previous, acceleration, receipt.observation, interval);
            if (result.failure == PhysicsContinuationFailure::none)
                result.failure = checked;
            acceleration = (receipt.observation.velocity - previous.velocity) / interval;
            previous = receipt.observation;
        });
    result.finalAcceleration = acceleration;
    if (!result.replay.succeeded && result.failure == PhysicsContinuationFailure::none)
        result.failure = PhysicsContinuationFailure::replay;
    if (result.replay.succeeded && result.failure == PhysicsContinuationFailure::none)
        result.failure = policy.terminal(previous, acceleration);
    return result;
}
} // namespace rgn::test_lab::physics_detail
