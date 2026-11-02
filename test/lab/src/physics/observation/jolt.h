#pragma once

#include <rgn/test_lab/physics/step.h>

#include <cstddef>
#include <optional>
#include <span>

#include "../context.h"
#include "../jolt_context.h"
#include "cohort.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
struct JoltBodyObservationBinding {
    JPH::BodyID body;
    float actuatorMass;
    float maximumAcceleration;
};
// Same raw body read for the individual Context and a scene cohort. Preserve
// actual nonfinite facts here; certification belongs to the consuming kernel.
// Missing IDs/locks are invalidSource; a non-dynamic/non-rigid body is an
// unsupportedSource. No geometry traversal, mutation, allocation or body borrow.
[[nodiscard]] PhysicsBodyObservationRead readJoltBodyObservation(const JPH::PhysicsSystem&,
                                                                 const JoltBodyObservationBinding&);

// Consumer-sized actuation port: same lock/field primitive, without reading
// pose/activity or constructing cohort metadata. Preserve the individual
// Context's optional result and raw nonfinite facts. O(1) local work/stack;
// backend locking/refcount costs remain separate, with no CPU gain claimed.
[[nodiscard]] std::optional<PhysicsActuationObservation>
readJoltActuationObservation(const JPH::PhysicsSystem&, const JoltBodyObservationBinding&);

// Borrowed adapter for the shared observation port. The host owns a sorted,
// stable binding set and serializes Context/configuration access through return.
// Scene identity includes backend generation; bindings contain only the user's
// relevant actuation inputs. Revalidation compares those values independently
// of the backend epoch. No callback/binding/World is retained in returned facts.
struct JoltCohortObservationSource {
    const JoltPhysicsContext& context;
    std::span<const JoltBodyObservationBinding> bindings;
    [[nodiscard]] std::size_t count() const noexcept {
        return bindings.size();
    }
    [[nodiscard]] bool available() const noexcept {
        return context.initialized;
    }
    [[nodiscard]] PhysicsSourceStamp stamp() const noexcept {
        return context.sourceStamp();
    }
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp& expected) const noexcept {
        return context.currentSource(expected);
    }
    [[nodiscard]] PhysicsBodyObservationRead bodyAt(std::size_t index) const;
};
static_assert(PhysicsCohortObservationSource<JoltCohortObservationSource>);
} // namespace rgn::test_lab::physics_detail
