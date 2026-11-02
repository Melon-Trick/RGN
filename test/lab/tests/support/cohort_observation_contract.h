#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <span>
#include <stdexcept>

#include "../../src/physics/context.h"
#include "../../src/physics/observation/cohort.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::cohort_observation {
using namespace physics_detail;
struct ReadFault final : std::runtime_error {
    ReadFault() : std::runtime_error("cohort observation fixture fault") {}
};
struct ScriptSource {
    mutable PhysicsSourceStamp epoch;
    std::array<PhysicsBodyObservation, 6> bodies;
    std::size_t size;
    mutable std::size_t queries{};
    bool ready{true}, staleOnRead{}, throwing{}, unsupported{};
    [[nodiscard]] std::size_t count() const {
        return size;
    }
    [[nodiscard]] bool available() const {
        return ready;
    }
    [[nodiscard]] PhysicsSourceStamp stamp() const {
        return epoch;
    }
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp& value) const {
        return epoch.identity == value.identity && epoch.revision == value.revision;
    }
    [[nodiscard]] PhysicsBodyObservationRead bodyAt(std::size_t index) const {
        ++queries;
        if (throwing)
            throw ReadFault{};
        if (unsupported)
            return PhysicsBranchFailure::unsupportedSource;
        if (staleOnRead)
            ++epoch.revision;
        return bodies[index];
    }
};
template <PhysicsCohortObservationSource Source>
struct ForwardSource {
    const Source& source;
    [[nodiscard]] std::size_t count() const {
        return source.count();
    }
    [[nodiscard]] bool available() const {
        return source.available();
    }
    [[nodiscard]] PhysicsSourceStamp stamp() const {
        return source.stamp();
    }
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp& value) const {
        return source.currentSource(value);
    }
    [[nodiscard]] PhysicsBodyObservationRead bodyAt(std::size_t index) const {
        return source.bodyAt(index);
    }
};
static_assert(PhysicsCohortObservationSource<ScriptSource>);
static_assert(PhysicsCohortObservationSource<ForwardSource<ScriptSource>>);
inline ScriptSource scripted(const PhysicsSourceStamp& epoch, std::size_t count, float scale) {
    ScriptSource source{epoch, {}, count};
    for (std::size_t i = 0; i < source.bodies.size(); ++i)
        source.bodies[i] = {
            static_cast<std::uint64_t>(i + 1),
            {static_cast<float>(i) * scale, 0, scale},
            {{scale, 0, 0}, {0, 0, -scale}, 1, 0, .5F, 10 * scale, 2, 8 * scale, {}},
            true};
    return source;
}
template <PhysicsCohortObservationSource Source>
void selectedCase(int category, ScriptSource& state, const Source& source) {
    std::array<PhysicsBodyObservation, 6> staging;
    PhysicsBranchWork work{4};
    const auto read = [&] { return readPhysicsCohort(source, .5F, staging, work); };
    if (category == 0) {
        const auto frame = read();
        requireInputs(frame.captured() && frame.bodies == state.size && state.queries == state.size,
                      "whole source read once under one common epoch");
        requireInputs(
            validatePhysicsCohort(source, .5F, frame, std::span{staging}.first(state.size), work)
                    == PhysicsBranchFailure::none
                && state.queries == 2 * state.size && work.used() == 2,
            "same port validates all captured facts once");
    } else if (category == 1) {
        requireInputs(readPhysicsCohort(source, .5F, std::span{staging}.first(0), work).failure
                          == PhysicsBranchFailure::insufficientOutput,
                      "insufficient caller staging refuses before body queries");
        requireInputs(
            readPhysicsCohort(source, std::numeric_limits<float>::infinity(), staging, work).failure
                == PhysicsBranchFailure::invalidClock,
            "nonfinite host clock refuses without renewal");
        state.ready = false;
        requireInputs(read().failure == PhysicsBranchFailure::invalidSource && state.queries == 0
                          && work.used() == 3,
                      "invalid source retains all charged refusal credits");
    } else if (category == 2) {
        state.unsupported = true;
        const auto failed = read();
        requireInputs(failed.failure == PhysicsBranchFailure::unsupportedSource
                          && failed.bodies == 0 && !failed.source.identity,
                      "typed source refusal publishes no valid prefix metadata");
        state.unsupported = false;
        state.bodies[0].actuator.accumulatedForce.x = std::numeric_limits<float>::quiet_NaN();
        requireInputs(read().failure == PhysicsBranchFailure::invalidSource,
                      "nonfinite physical facts are not a certified cohort");
        state.bodies[0].actuator.accumulatedForce = {};
        if (state.size > 1)
            state.bodies[1].key = state.bodies[0].key;
        else
            state.bodies[0].position.x = std::numeric_limits<float>::infinity();
        requireInputs(read().failure == PhysicsBranchFailure::invalidSource && work.used() == 3,
                      "duplicate binding or invalid observation refuses without publication");
    } else if (category == 3) {
        state.staleOnRead = true;
        const auto changed = read();
        requireInputs(changed.failure == PhysicsBranchFailure::staleSource && changed.bodies == 0,
                      "epoch mutation during a cohort read refuses every staged body");
        state.staleOnRead = false;
        state.throwing = true;
        bool caught{};
        try {
            (void)read();
        } catch (const ReadFault&) {
            caught = true;
        }
        requireInputs(caught && work.used() == 2,
                      "original read exception propagates with credit retained and no retry");
    } else {
        const auto frame = read();
        const auto expected = std::span{staging}.first(state.size);
        const auto before = state.queries;
        requireInputs(validatePhysicsCohort(source, .75F, frame, expected, work)
                              == PhysicsBranchFailure::staleSource
                          && state.queries == before,
                      "clock change refuses before body queries");
        state.bodies[state.size - 1].actuator.actuatorMass *= 2;
        requireInputs(validatePhysicsCohort(source, .5F, frame, expected, work)
                          == PhysicsBranchFailure::staleObservation,
                      "unversioned binding input change cannot renew a captured body");
        PhysicsBranchWork empty{0};
        const auto queries = state.queries;
        requireInputs(readPhysicsCohort(source, .5F, staging, empty).failure
                              == PhysicsBranchFailure::workLimit
                          && state.queries == queries && empty.used() == 0,
                      "quota refusal never invokes the source");
    }
}
inline void run(int category, const PhysicsSourceStamp& token) {
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (std::size_t count : {1U, 3U, 6U}) {
            auto direct = scripted(token, count, scale);
            selectedCase(category, direct, direct);
            auto wrapped = scripted(token, count, scale);
            selectedCase(category, wrapped, ForwardSource<ScriptSource>{wrapped});
            cases += 2;
        }
    requireInputs(cases == 18,
                  "two interchangeable sources share every cohort observation category");
    std::cout << "cohort_observation_script category=" << category << " cases=" << cases
              << " adapters=2\n";
}
} // namespace rgn::test_lab::test::cohort_observation
