// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "preparation.h"
#include "controls.h"
#include "model.h"
#include "values.h"
#include "../support/sequence.h"
#include "declared_controls.h"
#include "rgn_internal_jni_movement_NativeDeclaredPreparation.h"
#include <rgn/movement/sampled_movement.h>
#include <bit>
#include <vector>

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
void require(bool value, MovementStatus status = MovementStatus::invalidInput) {
    if (!value)
        throw PreparationRefusal{status};
}
struct InputBudget {
    std::size_t remaining;
    void charge(std::size_t count, std::size_t width) {
        require(count <= remaining / width, MovementStatus::memoryLimit);
        remaining -= count * width;
    }
};
DeclaredControls controls() noexcept {
    return {sizeof(rgn::MovementDescription) + sizeof(rgn::SourceRevision)
                + sizeof(std::shared_ptr<const rgn::MovementModel>),
            sizeof(rgn::SampledMovementInput) + sizeof(std::shared_ptr<const rgn::MovementModel>),
            sizeof(rgn::SampledMovementStep),
            sizeof(rgn::MovementPhase)};
}
std::size_t count(Sequence& list, jobject input) {
    const auto value = list.count(input);
    require(value >= 0);
    return static_cast<std::size_t>(value);
}
std::pmr::vector<std::shared_ptr<const rgn::MovementModel>> models(JNIEnv& env,
                                                                   jobject cubic,
                                                                   jobject sampled,
                                                                   std::size_t cubicCount,
                                                                   std::size_t sampledCount,
                                                                   rgn::SourceRevision world,
                                                                   rgn::MovementBody body,
                                                                   std::size_t inputBytes,
                                                                   InputBudget& budget,
                                                                   rgn::WorkBudget& work,
                                                                   rgn::QuotaResource& conversion) {
    Sequence list(env);
    const auto cubicType =
        checked(env, env.FindClass("rgn/internal/jni/movement/NativeDeclaredPreparation$Cubic"));
    std::pmr::vector<std::shared_ptr<const rgn::MovementModel>> result(&conversion);
    result.reserve(cubicCount + sampledCount);
    // M choices/P phases/S ticks: O(M+P+S) conversion and charged work,
    // O(M+P+largest trace) bounded PMR. No temporary model peers or grants.
    // Each native model is built once; phases share it. Fixed model controls,
    // trace payload allowances, VM/allocator and physical preparation differ.
    for (std::size_t index = 0; index < cubicCount; ++index) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(cubic, static_cast<jint>(index));
        requireInstance(env, row, cubicType);
        Record value(env, row);
        const auto created =
            rgn::MovementBuilder(
                description(env, value.object("description", "Lrgn/movement/MovementDescription;")))
                .build(readRevision(env, value.object("revision", "Lrgn/support/Revision;")));
        require(bool(created.model), created.status);
        result.push_back(created.model);
    }
    for (std::size_t index = 0; index < sampledCount; ++index) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto trace = list.at(sampled, static_cast<jint>(index));
        Record value(env, trace);
        std::size_t bytes{};
        const auto created =
            createSampledModel(env,
                               world,
                               body,
                               trace,
                               navigation::size(value.wide("maximumBytes")),
                               budget.remaining + sizeof(rgn::SampledMovementInput),
                               inputBytes,
                               work,
                               conversion,
                               bytes);
        require(bool(created.model), created.status);
        require(bytes >= sizeof(rgn::SampledMovementInput));
        budget.charge(bytes - sizeof(rgn::SampledMovementInput), 1);
        result.push_back(created.model);
    }
    require(count(list, cubic) == cubicCount && count(list, sampled) == sampledCount);
    return result;
}
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeDeclaredPreparation_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] { return generated::copyValue(*env, movement::controls()); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeDeclaredPreparation_prepareValue(
    JNIEnv* env, jclass, jobject declaration, jobject cubic, jobject world) {
    return invoke<jobject>(*env, [&] {
        Record input(*env, declaration);
        Record limits(*env, input.object("limits", "Lrgn/movement/preparation/PreparationLimits;"));
        const auto inputBytes = navigation::size(limits.wide("inputBytes"));
        rgn::QuotaResource conversion(inputBytes, *std::pmr::new_delete_resource());
        std::unique_ptr<navigation::PlanPeer> plan;
        const auto finish = [&](rgn::MovementStatus status, rgn::MovementRefusal refusal = {}) {
            rgn::NavigationProblem problem;
            if (status != rgn::MovementStatus::ready) {
                problem.issue = rgn::NavigationIssue::movement;
                problem.movement = status;
                problem.refusal = refusal;
            }
            return navigation::publishPlan(*env, problem, std::move(plan));
        };
        try {
            Sequence list(*env);
            const auto sampled = input.object("sampledMoves", "Ljava/util/List;");
            const auto phases = input.object("phases", "Ljava/util/List;");
            const auto cubicCount = movement::count(list, cubic),
                       sampledCount = movement::count(list, sampled),
                       phaseCount = movement::count(list, phases);
            const auto maximumChoices = navigation::size(limits.wide("movementChoices"));
            movement::require(cubicCount <= maximumChoices
                                  && sampledCount <= maximumChoices - cubicCount
                                  && phaseCount <= navigation::size(limits.wide("sequencePhases")),
                              rgn::MovementStatus::memoryLimit);
            movement::InputBudget budget{inputBytes};
            const auto controls = movement::controls();
            budget.charge(cubicCount, controls.cubicBytes);
            budget.charge(sampledCount, controls.sampledBytes);
            budget.charge(phaseCount, controls.phaseBytes);
            const auto setup =
                movement::sequenceSetup(*env,
                                        declaration,
                                        navigation::size(limits.wide("checkBytes")),
                                        {navigation::size(limits.wide("sequencePhases")),
                                         navigation::size(limits.wide("sequenceScratchBytes")),
                                         navigation::size(limits.wide("sequenceBytes"))},
                                        navigation::size(limits.wide("samplingBytes")),
                                        navigation::size(limits.wide("work")));
            plan = movement::sequencePlan(*env, world, setup);
            movement::require(plan->work.consume(cubicCount + sampledCount)
                                  && plan->work.consume(phaseCount),
                              rgn::MovementStatus::workLimit);
            const auto traceType = checked(*env, env->FindClass("rgn/movement/SampledMovement"));
            for (std::size_t index = 0; index < sampledCount; ++index) {
                LocalFrame frame(*env, 16);
                if (!frame.valid())
                    throw JavaException{};
                const auto trace = list.at(sampled, static_cast<jint>(index));
                requireInstance(*env, trace, traceType);
                Record value(*env, trace);
                budget.charge(navigation::size(value.wide("maximumBytes")), 1);
            }
            const auto source =
                movement::readRevision(*env, input.object("world", "Lrgn/support/Revision;"));
            auto models = movement::models(*env,
                                           cubic,
                                           sampled,
                                           cubicCount,
                                           sampledCount,
                                           source,
                                           setup.request.body,
                                           inputBytes,
                                           budget,
                                           plan->work,
                                           conversion);
            const auto phaseType = checked(
                *env, env->FindClass("rgn/movement/preparation/MovementSequenceRequest$Phase"));
            std::pmr::vector<rgn::MovementPhase> converted(&conversion);
            converted.reserve(phaseCount);
            for (std::size_t index = 0; index < phaseCount; ++index) {
                LocalFrame frame(*env, 32);
                if (!frame.valid())
                    throw JavaException{};
                const auto row = list.at(phases, static_cast<jint>(index));
                requireInstance(*env, row, phaseType);
                Record value(*env, row);
                const auto selected = value.integer("moveIndex");
                movement::require(selected >= 0
                                  && static_cast<std::size_t>(selected) < models.size());
                converted.push_back(
                    {models[selected],
                     {},
                     value.number("duration"),
                     movement::readState(*env, value.object("endpoint", "Lrgn/movement/State;"))});
            }
            movement::require(movement::count(list, phases) == phaseCount);
            const auto prepared = movement::prepareSequence(*plan, setup, converted);
            return finish(prepared.status, prepared.refusal);
        } catch (const movement::PreparationRefusal& error) {
            return finish(error.status);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(rgn::MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            return finish(rgn::MovementStatus::allocationFailure);
        }
    });
}
