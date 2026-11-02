#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <span>

#include "../../src/physics/context.h"
#include "../../src/physics/jolt_context.h"
#include "../../src/physics/jolt_coordinates.h"
#include "../../src/physics/jolt_scene_capture.h"
#include "../../src/physics/observation/cohort.h"
#include "../../src/physics/observation/jolt.h"
#include "jolt_context_access.h"
#include "world_inputs_contract.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::test::cohort_observation {
using namespace physics_detail;
struct AuditedJolt {
    JoltCohortObservationSource source;
    mutable std::size_t queries{};
    [[nodiscard]] std::size_t count() const {
        return source.count();
    }
    [[nodiscard]] bool available() const {
        return source.available();
    }
    [[nodiscard]] PhysicsSourceStamp stamp() const {
        return source.stamp();
    }
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp& expected) const {
        return source.currentSource(expected);
    }
    [[nodiscard]] PhysicsBodyObservationRead bodyAt(std::size_t i) const {
        ++queries;
        return source.bodyAt(i);
    }
};
inline void order(std::array<JoltBodyObservationBinding, 3>& bindings) {
    std::sort(bindings.begin(), bindings.end(), [](const auto& a, const auto& b) {
        return a.body.GetIndexAndSequenceNumber() < b.body.GetIndexAndSequenceNumber();
    });
}
struct SavedPhysics {
    std::array<std::byte, 16384> bytes;
    std::size_t size;
};
inline SavedPhysics save(const JoltPhysicsContext& context) {
    SavedPhysics value;
    const auto size =
        captureJoltSceneState(JoltPhysicsContextTestAccess::backend(context), value.bytes);
    requireInputs(size.has_value(), "bounded observer source snapshot");
    value.size = *size;
    return value;
}
template <std::size_t N>
struct CapturedFrame {
    std::array<Vec3, N> positions, velocities;
    std::array<bool, N> active;
    std::array<bool, N*(N - 1) / 2> contacts;
    PhysicsState primary;
};
template <std::size_t N>
CapturedFrame<N> capturedFrame(const JoltPhysicsContext& context,
                               const std::array<JPH::BodyID, N>& ids) {
    CapturedFrame<N> frame;
    const auto& physics = JoltPhysicsContextTestAccess::backend(context);
    const auto& bodies = physics.GetBodyInterface();
    for (std::size_t i = 0; i < N; ++i) {
        frame.positions[i] = fromPhysics(bodies.GetPosition(ids[i]));
        frame.velocities[i] = fromPhysicsVector(bodies.GetLinearVelocity(ids[i]));
        frame.active[i] = bodies.IsActive(ids[i]);
        for (std::size_t j = 0; j < i; ++j)
            frame.contacts[i * (i - 1) / 2 + j] = physics.WereBodiesInContact(ids[i], ids[j]);
    }
    frame.primary = context.state;
    return frame;
}
template <std::size_t N>
bool sameCapturedFrame(const CapturedFrame<N>& actual, const CapturedFrame<N>& expected) {
    return actual.positions == expected.positions && actual.velocities == expected.velocities
           && actual.active == expected.active && actual.contacts == expected.contacts
           && test::sameInputState(actual.primary, expected.primary);
}
inline void realCase(JoltPhysicsContext& context,
                     const std::array<JPH::BodyID, 3>& agents,
                     const std::array<float, 3>& masses,
                     float acceleration,
                     int category,
                     std::size_t variant) {
    std::array<JoltBodyObservationBinding, 3> bindings;
    for (std::size_t i = 0; i < bindings.size(); ++i)
        bindings[i] = {agents[i], masses[i], acceleration};
    order(bindings);
    const AuditedJolt source{{context, bindings}};
    PhysicsBranchWork work{5};
    std::array<PhysicsBodyObservation, 3> bodies;
    const auto before = save(context);
    const auto stamp = context.sourceStamp();
    const auto frame = readPhysicsCohort(source, .5F, bodies, work);
    requireInputs(frame.captured() && frame.bodies == 3 && source.queries == 3,
                  "three agents observed under the same actual scene identity/epoch");
    requireInputs(validatePhysicsCohort(source, .5F, frame, bodies, work)
                          == PhysicsBranchFailure::none
                      && source.queries == 6,
                  "whole actual cohort validates under the original clock");
    const auto after = save(context);
    requireInputs(context.currentSource(stamp) && before.size == after.size
                      && std::equal(before.bytes.begin(),
                                    before.bytes.begin() + static_cast<std::ptrdiff_t>(before.size),
                                    after.bytes.begin()),
                  "capture/validation never mutate the solver, callbacks, time or epoch");
    if (category == 1) {
        bindings[1].actuatorMass *= 2;
        requireInputs(validatePhysicsCohort(source, .5F, frame, bodies, work)
                          == PhysicsBranchFailure::staleObservation,
                      "changed host binding mass refuses despite unchanged physical scene");
        bindings[1].actuatorMass *= .5F;
        const auto count = source.queries;
        requireInputs(validatePhysicsCohort(source, .75F, frame, bodies, work)
                              == PhysicsBranchFailure::staleSource
                          && source.queries == count,
                      "host time cannot be reconstructed or silently renewed");
        bindings[2].maximumAcceleration *= 2;
        requireInputs(validatePhysicsCohort(source, .5F, frame, bodies, work)
                          == PhysicsBranchFailure::staleObservation,
                      "changed secondary actuation capability refuses");
    } else if (category == 2) {
        JoltPhysicsContextTestAccess::editBackend(context, [&](JPH::PhysicsSystem& physics) {
            physics.GetBodyInterface().AddForce(
                agents[1], toPhysicsVector({1, 0, 0}), JPH::EActivation::DontActivate);
        });
        const auto count = source.queries;
        requireInputs(validatePhysicsCohort(source, .5F, frame, bodies, work)
                              == PhysicsBranchFailure::staleSource
                          && source.queries == count,
                      "force-only physical write invalidates the full cohort before queries");
        std::array<PhysicsBodyObservation, 3> fresh;
        const auto next = readPhysicsCohort(source, .5F, fresh, work);
        bool force{};
        for (std::size_t i = 0; i < fresh.size(); ++i) {
            requireInputs(fresh[i].position == bodies[i].position
                              && fresh[i].actuator.velocity == bodies[i].actuator.velocity,
                          "force mutation leaves all agent poses and velocities unchanged");
            force =
                force || fresh[i].actuator.accumulatedForce != bodies[i].actuator.accumulatedForce;
        }
        requireInputs(next.captured() && force,
                      "fresh explicit observation retains the actual secondary force");
        requireInputs(context.allowSleeping(true), "actual host sleep policy changed");
        requireInputs(validatePhysicsCohort(source, .5F, next, fresh, work)
                          == PhysicsBranchFailure::staleSource,
                      "policy-only mutation cannot hide behind identical visible values");
    } else if (category == 3) {
        bindings[0].body = JoltPhysicsContextTestAccess::roles(context)[0];
        order(bindings);
        const auto failed = readPhysicsCohort(source, .5F, bodies, work);
        requireInputs(failed.failure == PhysicsBranchFailure::unsupportedSource
                          && failed.bodies == 0 && !failed.source.identity,
                      "static environment role is not accepted as a controlled dynamic agent");
    } else if (category == 4) {
        PhysicsBranchWork exhausted{0};
        const auto queries = source.queries;
        requireInputs(readPhysicsCohort(source, .5F, bodies, exhausted).failure
                              == PhysicsBranchFailure::workLimit
                          && source.queries == queries,
                      "actual body source is never called without admitted work");
        const JoltPhysicsContext unrelated;
        auto wrong = frame;
        wrong.source = unrelated.sourceStamp();
        requireInputs(validatePhysicsCohort(source, .5F, wrong, bodies, work)
                              == PhysicsBranchFailure::staleSource
                          && source.queries == queries,
                      "identical numeric body IDs cannot cross scene identities");
    }
    std::cout << "cohort_observation_jolt category=" << category << " variant=" << variant
              << " bodies=3 work=" << work.used() << " queries=" << source.queries
              << " updates=0\n";
}
} // namespace rgn::test_lab::test::cohort_observation
