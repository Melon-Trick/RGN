#pragma once

#include <concepts>
#include <functional>
#include <span>
#include <utility>

#include "../context.h"
#include "cohort.h"

namespace rgn::test_lab::physics_detail {
// Synchronous snapshot operation: writes only caller-owned unpublished storage,
// never advances/mutates the source, reenters, retries or publishes motion. Its
// result describes storage/backend failure; exceptions propagate unchanged.
// The host serializes the source and bindings for the whole composition. The
// post-read rejects detectable mutations; it cannot make concurrent access safe
// or prove immutable shape/material data that the source contract does not own.
template <class Capture>
concept PhysicsCohortCapture = requires(Capture& capture) {
    { std::invoke(capture) } -> std::same_as<PhysicsBranchFailure>;
};
namespace observation_detail {
// Substage of an already charged capture operation, as in JoltPhysicsBranch.
// N observed bodies: O(N) local read/check time, O(1) auxiliary state and N
// caller-owned staging slots. Capture costs, backend locks, allocations and
// token refcounts/reclamation are separate. No asymptotic/CPU gain is claimed.
// Only success publishes usable observation metadata; partially written staging
// or snapshot bytes on refusal/exception remain the caller's cleanup concern.
template <PhysicsCohortObservationSource Source, PhysicsCohortCapture Capture>
[[nodiscard]] PhysicsCohortObservation
prepareCaptureAfterAdmission(const Source& source,
                             float time,
                             std::span<PhysicsBodyObservation> staging,
                             Capture&& capture) {
    auto observed = readAfterAdmission(source, time, staging);
    if (!observed.captured())
        return observed;
    const auto failure = std::invoke(capture);
    if (failure != PhysicsBranchFailure::none)
        return refusedPhysicsCohort(failure);
    const auto checked =
        validateAfterAdmission(source, time, observed, staging.first(observed.bodies));
    if (checked != PhysicsBranchFailure::none)
        return refusedPhysicsCohort(checked);
    return observed;
}
} // namespace observation_detail

// One cumulative credit covers observation, snapshot and post-validation,
// including refusal/throw. Neither a read-set nor closed snapshot grants live
// application; the existing owner still revalidates and obtains host permission.
template <PhysicsCohortObservationSource Source, PhysicsCohortCapture Capture>
[[nodiscard]] PhysicsCohortObservation
preparePhysicsCohortCapture(const Source& source,
                            float time,
                            std::span<PhysicsBodyObservation> staging,
                            PhysicsBranchWork& work,
                            Capture&& capture) {
    if (!work.admit())
        return refusedPhysicsCohort(PhysicsBranchFailure::workLimit);
    return observation_detail::prepareCaptureAfterAdmission(
        source, time, staging, std::forward<Capture>(capture));
}
} // namespace rgn::test_lab::physics_detail
