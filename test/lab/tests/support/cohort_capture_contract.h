#pragma once

#include <rgn/test_lab/physics/step.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <span>

#include "../../src/physics/application.h"
#include "../../src/physics/context.h"
#include "../../src/physics/jolt_context.h"
#include "../../src/physics/jolt_scene_capture.h"
#include "../../src/physics/observation/capture.h"
#include "../../src/physics/observation/cohort.h"
#include "../../src/physics/observation/jolt.h"
#include "cohort_observation_contract.h"
#include "jolt_cohort_observation_contract.h"
#include "jolt_context_access.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::cohort_capture {
using namespace physics_detail;
template <PhysicsCohortObservationSource Source>
void scriptedCase(int category, cohort_observation::ScriptSource& state, const Source& source) {
    std::array<PhysicsBodyObservation, 6> staging;
    PhysicsBranchWork work{1};
    std::size_t calls{};
    if (category == 1)
        state.unsupported = true;
    bool caught{};
    PhysicsCohortObservation result;
    try {
        result = preparePhysicsCohortCapture(source, .5F, staging, work, [&] {
            ++calls;
            if (category == 2)
                return PhysicsBranchFailure::storageLimit;
            if (category == 3)
                state.bodies[state.size - 1].actuator.actuatorMass *= 2;
            if (category == 4)
                throw cohort_observation::ReadFault{};
            return PhysicsBranchFailure::none;
        });
    } catch (const cohort_observation::ReadFault&) {
        caught = true;
    }
    requireInputs(work.used() == 1 && calls == (category == 1 ? 0U : 1U),
                  "one admitted operation; no snapshot after a refused source read");
    const auto expected = std::array{PhysicsBranchFailure::none,
                                     PhysicsBranchFailure::unsupportedSource,
                                     PhysicsBranchFailure::storageLimit,
                                     PhysicsBranchFailure::staleObservation,
                                     PhysicsBranchFailure::unavailableSnapshot};
    requireInputs(result.failure == expected[static_cast<std::size_t>(category)]
                      && caught == (category == 4),
                  "snapshot failure, mutation and original exception preserve their causes");
    requireInputs(category == 0 ? result.captured() && result.bodies == state.size
                                : result.bodies == 0 && !result.source.identity,
                  "only the complete read/capture/revalidation publishes usable metadata");
    const auto queries = state.queries;
    const auto count = calls;
    const auto denied = preparePhysicsCohortCapture(source, .5F, staging, work, [&] {
        ++calls;
        return PhysicsBranchFailure::none;
    });
    requireInputs(denied.failure == PhysicsBranchFailure::workLimit && state.queries == queries
                      && calls == count,
                  "failed/successful operations never refund credits or retry implicitly");
}
inline void run(int category, const PhysicsSourceStamp& token) {
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (std::size_t count : {1U, 3U, 6U}) {
            auto direct = cohort_observation::scripted(token, count, scale);
            scriptedCase(category, direct, direct);
            auto wrapped = cohort_observation::scripted(token, count, scale);
            scriptedCase(
                category,
                wrapped,
                cohort_observation::ForwardSource<cohort_observation::ScriptSource>{wrapped});
            cases += 2;
        }
    requireInputs(cases == 18, "capture composition substitutes both source adapters");
    std::cout << "cohort_capture_script category=" << category << " cases=" << cases
              << " adapters=2 work_per_case=1\n";
}
inline void realCase(JoltPhysicsContext& context,
                     const std::array<JoltBodyObservationBinding, 3>& original,
                     int category,
                     std::size_t variant) {
    auto bindings = original;
    cohort_observation::order(bindings);
    const cohort_observation::AuditedJolt source{{context, bindings}};
    std::array<PhysicsBodyObservation, 3> staging;
    PhysicsBranchWork work{1};
    std::size_t calls{};
    bool caught{};
    PhysicsCohortObservation result;
    const auto before = cohort_observation::save(context);
    try {
        result = preparePhysicsCohortCapture(source, .5F, staging, work, [&] {
            ++calls;
            if (category == 3) {
                const auto saved =
                    captureJoltSceneState(JoltPhysicsContextTestAccess::backend(context), {});
                requireInputs(!saved, "empty snapshot storage refuses without spilling to disk");
                return PhysicsBranchFailure::storageLimit;
            }
            const auto saved = cohort_observation::save(context);
            requireInputs(saved.size == before.size, "actual solver snapshot captured");
            // Deliberate host faults exercise post-validation, never a supported
            // concurrent mutation or a live-world rollback strategy.
            if (category == 1)
                bindings[1].actuatorMass *= 2;
            if (category == 2)
                JoltPhysicsContextTestAccess::editBackend(context, [](auto&) {});
            if (category == 4)
                throw cohort_observation::ReadFault{};
            return PhysicsBranchFailure::none;
        });
    } catch (const cohort_observation::ReadFault&) {
        caught = true;
    }
    const auto expected = std::array{PhysicsBranchFailure::none,
                                     PhysicsBranchFailure::staleObservation,
                                     PhysicsBranchFailure::staleSource,
                                     PhysicsBranchFailure::storageLimit,
                                     PhysicsBranchFailure::unavailableSnapshot};
    requireInputs(result.failure == expected[static_cast<std::size_t>(category)]
                      && caught == (category == 4) && calls == 1 && work.used() == 1,
                  "real capture preserves typed post-read/storage/exception causes and credit");
    requireInputs(category == 0 ? result.captured() && result.bodies == 3
                                : result.bodies == 0 && !result.source.identity,
                  "no usable read-set escapes a partial or changed physical capture");
    const auto after = cohort_observation::save(context);
    requireInputs(before.size == after.size
                      && std::equal(before.bytes.begin(),
                                    before.bytes.begin() + static_cast<std::ptrdiff_t>(before.size),
                                    after.bytes.begin()),
                  "capture, binding fault and epoch-only invalidation never advance the solver");
    const auto queries = source.queries;
    const auto denied = preparePhysicsCohortCapture(source, .5F, staging, work, [&] {
        ++calls;
        return PhysicsBranchFailure::none;
    });
    requireInputs(denied.failure == PhysicsBranchFailure::workLimit && calls == 1
                      && source.queries == queries,
                  "zero remaining quota invokes neither source nor capture adapter");
    std::cout << "cohort_capture_jolt category=" << category << " variant=" << variant
              << " bodies=3 work=" << work.used() << " queries=" << source.queries
              << " updates=0\n";
}
struct ApplicationReceipt {
    std::size_t bodies;
};
template <PhysicsCohortObservationSource Source>
void scriptApplicationCase(int category,
                           cohort_observation::ScriptSource& state,
                           const Source& source) {
    std::array<PhysicsBodyObservation, 6> staging;
    PhysicsBranchWork work{4};
    const auto captured = readPhysicsCohort(source, .5F, staging, work);
    bool consumed{}, caught{};
    std::size_t applies{}, validations{};
    if (category == 1)
        ++state.epoch.revision;
    const auto validate = [&] {
        ++validations;
        if (category == 3) {
            requireInputs(work.admit(), "throwing validation retains its credit");
            throw cohort_observation::ReadFault{};
        }
        return validatePhysicsCohort(
            source, .5F, captured, std::span{staging}.first(state.size), work);
    };
    const auto apply = [&] {
        ++applies;
        if (category == 4)
            throw cohort_observation::ReadFault{};
        return ApplicationReceipt{state.size};
    };
    PhysicsApplicationResult<ApplicationReceipt> result{PhysicsBranchFailure::unavailableSnapshot};
    try {
        result = applyPhysicsAttempt(consumed,
                                     work,
                                     category == 2 ? PhysicsApplicationPermission::denied
                                                   : PhysicsApplicationPermission::permitted,
                                     validate,
                                     apply);
    } catch (const cohort_observation::ReadFault&) {
        caught = true;
    }
    requireInputs(consumed && caught == (category >= 3)
                      && applies == (category == 0 || category == 4 ? 1U : 0U)
                      && validations == (category == 2 ? 0U : 1U)
                      && work.used() == (category == 2 ? 2U : 3U),
                  "terminal gate preserves original consumption, debit and exception order");
    if (category == 0)
        requireInputs(std::get<ApplicationReceipt>(result).bodies == state.size,
                      "application returns its original owned receipt");
    if (category == 1)
        requireInputs(std::get<PhysicsBranchFailure>(result) == PhysicsBranchFailure::staleSource,
                      "full captured source refuses before any application callback");
    if (category == 2)
        requireInputs(std::get<PhysicsApplicationRefusal>(result)
                          == PhysicsApplicationRefusal::permissionDenied,
                      "host permission precedes any source validation");
    const auto previous = std::array{applies, validations, state.queries};
    const auto denied = applyPhysicsAttempt(
        consumed, work, PhysicsApplicationPermission::permitted, validate, apply);
    requireInputs(std::get<PhysicsApplicationRefusal>(denied)
                          == PhysicsApplicationRefusal::alreadyAttempted
                      && previous == std::array{applies, validations, state.queries},
                  "refusal/throw never enables a second validation or application");
}
inline void applicationScript(int category, const PhysicsSourceStamp& token) {
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (std::size_t count : {1U, 3U, 6U}) {
            auto direct = cohort_observation::scripted(token, count, scale);
            scriptApplicationCase(category, direct, direct);
            auto wrapped = cohort_observation::scripted(token, count, scale);
            scriptApplicationCase(
                category,
                wrapped,
                cohort_observation::ForwardSource<cohort_observation::ScriptSource>{wrapped});
            cases += 2;
        }
    std::cout << "cohort_application_script category=" << category << " cases=" << cases
              << " adapters=2\n";
}
template <class Capture, class Counter>
void applicationCase(Capture& captured,
                     JoltPhysicsContext& context,
                     PhysicsBranchWork& work,
                     int category,
                     std::size_t variant,
                     const Counter& updates) {
    const auto previousState = context.state;
    if (category == 1)
        requireInputs(context.allowSleeping(true), "host changes the actual source policy");
    const auto before = cohort_observation::save(context);
    const auto steps = updates();
    const auto used = work.used();
    const auto invoke = [&] {
        return captured.applySource(context,
                                    category == 3 ? .5F : 0.F,
                                    category == 2 ? PhysicsApplicationPermission::denied
                                                  : PhysicsApplicationPermission::permitted);
    };
    const auto result = category == 4 ? work.withReserved(work.remaining(), invoke) : invoke();
    const auto* actual = std::get_if<PhysicsStepResult>(&result);
    if (category == 0)
        requireInputs(actual && actual->succeeded() && updates() == steps + 1,
                      "whole cohort validates before one actual shared solver Update");
    else {
        if (category == 2)
            requireInputs(std::get<PhysicsApplicationRefusal>(result)
                              == PhysicsApplicationRefusal::permissionDenied,
                          "explicit host refusal permits no physical staging");
        else
            requireInputs(std::get<PhysicsBranchFailure>(result)
                              == (category == 4 ? PhysicsBranchFailure::workLimit
                                                : PhysicsBranchFailure::staleSource),
                          "retained read-set rejects changed source/time or exhausted quota");
        const auto after = cohort_observation::save(context);
        requireInputs(
            !actual && updates() == steps && sameInputState(previousState, context.state)
                && before.size == after.size
                && std::equal(before.bytes.begin(),
                              before.bytes.begin() + static_cast<std::ptrdiff_t>(before.size),
                              after.bytes.begin()),
            "refusal preserves every body/solver byte and issues no Update");
    }
    const auto debit = work.used() - used;
    requireInputs(debit
                      == (category == 4   ? 0U
                          : category == 2 ? 1U
                                          : 2U),
                  "application and reached source-read keep their exact original-ledger scopes");
    const auto denied = captured.applySource(context, 0, PhysicsApplicationPermission::permitted);
    requireInputs(
        std::get<PhysicsApplicationRefusal>(denied) == PhysicsApplicationRefusal::alreadyAttempted
            && updates() == steps + (category == 0 ? 1U : 0U) && work.used() == used + debit + 1,
        "terminal failure/success cannot reapply or refund work");
    std::cout << "cohort_application_jolt category=" << category << " variant=" << variant
              << " bodies=3 work=" << debit << " updates=" << updates() - steps
              << " duplicate_refused=1\n";
}
} // namespace rgn::test_lab::test::cohort_capture
