#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

#include "../context.h"

namespace rgn::test_lab::physics_detail {
// Owned physical facts, not a body borrow, prediction or movement grant. key is
// opaque within the pinned scene identity, including its backend generation.
// User actuation inputs remain distinct from the backend's rounded inverse mass.
struct PhysicsBodyObservation {
    std::uint64_t key;
    Vec3 position;
    PhysicsActuationObservation actuator;
    bool active;
};
using PhysicsBodyObservationRead = std::variant<PhysicsBodyObservation, PhysicsBranchFailure>;
struct PhysicsCohortObservation {
    PhysicsBranchFailure failure{PhysicsBranchFailure::unavailableSnapshot};
    PhysicsSourceStamp source;
    float sourceTime{};
    std::size_t bodies{};
    [[nodiscard]] bool captured() const noexcept {
        return failure == PhysicsBranchFailure::none;
    }
};
// Owned ordered scene facts. Pair slot i*(i-1)/2+j represents j<i; primary
// sidecars keep the existing Context observation. No source token or grant.
template <std::size_t N>
struct PhysicsCohortFrame {
    std::array<Vec3, N> positions, velocities;
    std::array<bool, N> active;
    std::array<bool, N*(N - 1) / 2> contacts;
    PhysicsState primary;
};
template <std::size_t N>
[[nodiscard]] bool samePhysicsCohortFrame(const PhysicsCohortFrame<N>& a,
                                          const PhysicsCohortFrame<N>& b) {
    const auto& x = a.primary;
    const auto& y = b.primary;
    return a.positions == b.positions && a.velocities == b.velocities && a.active == b.active
           && a.contacts == b.contacts && x.position == y.position && x.velocity == y.velocity
           && x.obstaclePosition == y.obstaclePosition && x.active == y.active
           && x.obstacleContacts == y.obstacleContacts && x.terrainContacts == y.terrainContacts;
}

// Synchronous serialized read port. count/available/stamp/currentSource are
// read-only and may not reenter. bodyAt reads each requested slot at most once,
// returns owned facts or a typed cause (never failure::none), and may throw.
// Keys must be strictly increasing: O(N) uniqueness without a hidden registry,
// sort, allocation or dependence on input fixture identities. Composition owns
// this keyed binding order, source lifetime and immutable actuation inputs.
template <class Source>
concept PhysicsCohortObservationSource =
    requires(const Source& source, const PhysicsSourceStamp& stamp, std::size_t index) {
        { source.count() } -> std::same_as<std::size_t>;
        { source.available() } -> std::same_as<bool>;
        { source.stamp() } -> std::same_as<PhysicsSourceStamp>;
        { source.currentSource(stamp) } -> std::same_as<bool>;
        { source.bodyAt(index) } -> std::same_as<PhysicsBodyObservationRead>;
    };

[[nodiscard]] inline bool finitePhysicsBodyObservation(const PhysicsBodyObservation& value) {
    const auto& a = value.actuator;
    return value.position.finite() && a.velocity.finite() && a.worldGravity.finite()
           && a.accumulatedForce.finite() && std::isfinite(a.gravityFactor)
           && std::isfinite(a.linearDamping) && std::isfinite(a.inverseMass)
           && std::isfinite(a.maximumLinearVelocity) && std::isfinite(a.actuatorMass)
           && std::isfinite(a.maximumAcceleration);
}
[[nodiscard]] inline bool samePhysicsBodyObservation(const PhysicsBodyObservation& a,
                                                     const PhysicsBodyObservation& b) {
    const auto& x = a.actuator;
    const auto& y = b.actuator;
    return a.key == b.key && a.position == b.position && a.active == b.active
           && x.velocity == y.velocity && x.worldGravity == y.worldGravity
           && x.gravityFactor == y.gravityFactor && x.linearDamping == y.linearDamping
           && x.inverseMass == y.inverseMass && x.maximumLinearVelocity == y.maximumLinearVelocity
           && x.actuatorMass == y.actuatorMass && x.maximumAcceleration == y.maximumAcceleration
           && x.accumulatedForce == y.accumulatedForce;
}
[[nodiscard]] inline PhysicsCohortObservation refusedPhysicsCohort(PhysicsBranchFailure failure) {
    return {failure, {}, 0, 0};
}

// One cumulative operation before validation/query, including refusal/throw.
// output is UNPUBLISHED caller staging, never a live frame: failure/throw can
// leave partial facts there, but publishes no usable metadata or valid count.
// Only a captured result admits that prefix for observation consumers. It does
// not admit motion. Check the scene epoch before/after the complete cohort.
// For N bodies: O(N) local time, O(1) auxiliary state and N caller output slots;
// locks, queries/callbacks, token refcounts and reclamation remain source costs.
// No allocation, World Update, retry, budget refund or temporal renewal.
// Internal substages of ONE already-admitted owner operation. Callers may
// compose these only after consuming their operation credit, including failures
// and exceptions; no new operation, refund or temporal grant is created here.
namespace observation_detail {
template <PhysicsCohortObservationSource Source>
[[nodiscard]] PhysicsCohortObservation
readAfterAdmission(const Source& source, float time, std::span<PhysicsBodyObservation> output) {
    if (!std::isfinite(time))
        return refusedPhysicsCohort(PhysicsBranchFailure::invalidClock);
    const auto count = source.count();
    if (output.size() < count)
        return refusedPhysicsCohort(PhysicsBranchFailure::insufficientOutput);
    if (!source.available())
        return refusedPhysicsCohort(PhysicsBranchFailure::invalidSource);
    const auto stamp = source.stamp();
    if (!stamp.identity || !source.currentSource(stamp))
        return refusedPhysicsCohort(PhysicsBranchFailure::staleSource);
    for (std::size_t i = 0; i < count; ++i) {
        const auto read = source.bodyAt(i);
        if (const auto* failure = std::get_if<PhysicsBranchFailure>(&read))
            return refusedPhysicsCohort(*failure == PhysicsBranchFailure::none
                                            ? PhysicsBranchFailure::invalidSource
                                            : *failure);
        const auto& body = std::get<PhysicsBodyObservation>(read);
        if (!finitePhysicsBodyObservation(body) || (i != 0 && body.key <= output[i - 1].key))
            return refusedPhysicsCohort(PhysicsBranchFailure::invalidSource);
        output[i] = body;
    }
    if (!source.currentSource(stamp))
        return refusedPhysicsCohort(PhysicsBranchFailure::staleSource);
    return {PhysicsBranchFailure::none, stamp, time, count};
}

// No output mutation: validate every captured body and relevant actuation fact,
// including binding mass/acceleration changes that do not change the backend
// epoch. Time is supplied by the owning host; exact comparison never refreshes
// a capture. Same O(N)/O(1) local bounds and one cumulative credit as capture.
template <PhysicsCohortObservationSource Source>
[[nodiscard]] PhysicsBranchFailure
validateAfterAdmission(const Source& source,
                       float time,
                       const PhysicsCohortObservation& captured,
                       std::span<const PhysicsBodyObservation> bodies) {
    if (!std::isfinite(time))
        return PhysicsBranchFailure::invalidClock;
    if (!captured.captured() || bodies.size() != captured.bodies)
        return PhysicsBranchFailure::unavailableSnapshot;
    if (!source.available())
        return PhysicsBranchFailure::invalidSource;
    if (time != captured.sourceTime || source.count() != bodies.size() || !captured.source.identity
        || !source.currentSource(captured.source))
        return PhysicsBranchFailure::staleSource;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto read = source.bodyAt(i);
        if (const auto* failure = std::get_if<PhysicsBranchFailure>(&read))
            return *failure == PhysicsBranchFailure::none ? PhysicsBranchFailure::invalidSource
                                                          : *failure;
        if (!samePhysicsBodyObservation(std::get<PhysicsBodyObservation>(read), bodies[i]))
            return PhysicsBranchFailure::staleObservation;
    }
    return source.currentSource(captured.source) ? PhysicsBranchFailure::none
                                                 : PhysicsBranchFailure::staleSource;
}
} // namespace observation_detail

// Standalone observation APIs retain their original one-credit admission.
template <PhysicsCohortObservationSource Source>
[[nodiscard]] PhysicsCohortObservation readPhysicsCohort(const Source& source,
                                                         float time,
                                                         std::span<PhysicsBodyObservation> output,
                                                         PhysicsBranchWork& work) {
    if (!work.admit())
        return refusedPhysicsCohort(PhysicsBranchFailure::workLimit);
    return observation_detail::readAfterAdmission(source, time, output);
}
template <PhysicsCohortObservationSource Source>
[[nodiscard]] PhysicsBranchFailure
validatePhysicsCohort(const Source& source,
                      float time,
                      const PhysicsCohortObservation& captured,
                      std::span<const PhysicsBodyObservation> bodies,
                      PhysicsBranchWork& work) {
    if (!work.admit())
        return PhysicsBranchFailure::workLimit;
    return observation_detail::validateAfterAdmission(source, time, captured, bodies);
}
} // namespace rgn::test_lab::physics_detail
