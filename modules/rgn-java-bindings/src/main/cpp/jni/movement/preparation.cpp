// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "controls.h"
#include "model.h"
#include "values.h"
#include "world.h"
#include "context.h"
#include "../navigation/plan/plan.h"
#include "../support/callback_dispatch.h"
#include "../support/sequence.h"
#include "sequence_controls.h"
#include "rgn_internal_jni_movement_NativePreparation.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
class EndpointQueries final : public rgn::MovementEndpointQueries {
public:
    EndpointQueries(JNIEnv& env, jobject value)
        : dispatch_(env, value, "rgn/internal/jni/movement/NativePreparationCallbacks", 48) {
        revision_ = dispatch_.method(
            env,
            "revision",
            "(Lrgn/movement/preparation/MovementEndpointQueries;)Lrgn/support/Revision;");
        resolve_ = dispatch_.method(
            env,
            "resolve",
            "(Lrgn/movement/preparation/MovementEndpointQueries;JLrgn/movement/preparation/MovementEndpointQueries$Context;J)Lrgn/movement/preparation/MovementEndpointQueries$Result;");
    }
    rgn::SourceRevision revision() const noexcept override {
        return dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject input) {
            auto value = env.CallStaticObjectMethod(type, revision_, input);
            pending(env);
            return readRevision(env, value);
        });
    }
    rgn::MovementEndpointResult resolve(rgn::MovementEndpointQuery id,
                                        const rgn::MovementEndpointContext& input,
                                        rgn::WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}};
        // One endpoint uses O(1) native/local state, the original grant and
        // scratch. Scope destruction follows the Java arena's retirement; no
        // endpoint, candidate, world copy or renewed budget is retained here.
        QueryScope scope(context);
        auto result = dispatch_.call(
            rgn::MovementEndpointResult{MovementStatus::callbackFailure, {}, {}},
            [&](JNIEnv& env, jclass type, jobject source) {
                auto data =
                    construct(env,
                              "rgn/movement/preparation/MovementEndpointQueries$Context",
                              "(Lrgn/movement/State;Lrgn/movement/State;Lrgn/movement/State;JJDD)V",
                              state(env, input.sequence.initial),
                              state(env, input.sequence.terminal),
                              state(env, input.initial),
                              std::bit_cast<jlong>(input.sequence.body.value),
                              static_cast<jlong>(input.phase),
                              input.elapsed,
                              input.duration);
                auto value = env.CallStaticObjectMethod(
                    type, resolve_, source, std::bit_cast<jlong>(id.value), data, scope.token());
                pending(env);
                Record output(env, value);
                const auto endpoint =
                    optionalValue(env, output.object("state", "Ljava/util/Optional;"));
                return rgn::MovementEndpointResult{
                    movementStatus(env, output.object("status", "Lrgn/movement/MovementStatus;")),
                    readRefusal(env, output.object("refusal", "Lrgn/movement/MovementRefusal;")),
                    endpoint ? std::optional{readState(env, endpoint)} : std::nullopt};
            });
        const auto failure = resourceStatus(scope.failure());
        if (failure != MovementStatus::ready)
            result = {failure, {}, {}};
        return result;
    }

private:
    CallbackDispatch dispatch_;
    jmethodID revision_{}, resolve_{};
};
struct Refusal {
    MovementStatus status;
};
void require(bool value, MovementStatus status = MovementStatus::invalidInput) {
    if (!value)
        throw Refusal{status};
}
SequenceControls controls() noexcept {
    const auto callbacks =
        std::max({World::metadataBytes(),
                  sizeof(rgn::MovementCandidate) + sizeof(rgn::MovementBodyCheck),
                  sizeof(rgn::MovementRequest) + sizeof(rgn::SourceRevision) + sizeof(double)
                      + sizeof(rgn::MovementPoseSample),
                  sizeof(rgn::MovementEndpointContext) + sizeof(rgn::MovementSequenceRequest)
                      + sizeof(rgn::MovementEndpointQuery) + sizeof(rgn::MovementEndpointResult)});
    return {sizeof(rgn::MovementSequenceRequest) + 2 * sizeof(rgn::SourceRevision)
                + sizeof(rgn::MovementExecutionSettings) + sizeof(rgn::MovementChecks)
                + sizeof(rgn::MovementSequenceLimits) + sizeof(rgn::MovementSequencePreparation)
                + 10 * sizeof(std::size_t),
            sizeof(rgn::MovementPhase),
            callbacks,
            navigation::PlanPeer::controlBytes() + World::controlBytes(),
            sizeof(EndpointQueries)};
}
jobject facts(JNIEnv& env,
              MovementStatus status,
              rgn::MovementRefusal refusal,
              rgn::SourceRevision request,
              const rgn::MovementSequenceStatistics& stats,
              const rgn::MovementSequence* sequence,
              std::uint64_t work,
              std::size_t conversion,
              std::size_t planBytes,
              std::size_t wireBytes) {
    const auto statistics = construct(env,
                                      "rgn/movement/preparation/MovementPreparation$Statistics",
                                      "(JJJJJJJJJ)V",
                                      static_cast<jlong>(work),
                                      static_cast<jlong>(stats.work),
                                      static_cast<jlong>(stats.preparedPhases),
                                      static_cast<jlong>(stats.peakScratchBytes),
                                      static_cast<jlong>(stats.residentBytes),
                                      static_cast<jlong>(stats.peakRetainedBytes),
                                      static_cast<jlong>(stats.controlBytes),
                                      static_cast<jlong>(conversion),
                                      static_cast<jlong>(planBytes));
    jobject prepared{};
    if (sequence) {
        const auto query = sequence->queryRevision();
        prepared = construct(env,
                             "rgn/movement/preparation/MovementPreparation$Sequence",
                             "(Lrgn/support/Revision;Ljava/util/Optional;DD)V",
                             revision(env, sequence->sourceRevision()),
                             optional(env, query ? revision(env, *query) : nullptr),
                             sequence->duration(),
                             sequence->cost());
    }
    return construct(
        env,
        "rgn/movement/preparation/MovementPreparation$Report",
        "(Lrgn/support/Status;Lrgn/support/Revision;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;Lrgn/movement/preparation/MovementPreparation$Statistics;Ljava/util/Optional;J)V",
        status == MovementStatus::refused && refusal == rgn::MovementRefusal::collision
            ? rgn_java::jni::status(env, "COLLISION")
            : publicStatus(env, status),
        revision(env, request),
        movementStatus(env, status),
        movement::refusal(env, refusal),
        statistics,
        optional(env, prepared),
        static_cast<jlong>(wireBytes));
}
jobject publish(JNIEnv& env, jobject report, std::unique_ptr<navigation::PlanPeer> peer) {
    const auto cause = Call::current()->cause();
    const auto finish = [&](jobject plan) {
        const auto value = construct(
            env,
            "rgn/internal/jni/movement/NativePreparation$Build",
            "(Lrgn/movement/preparation/MovementPreparation$Report;Ljava/util/Optional;Ljava/util/Optional;)V",
            report,
            optional(env, plan),
            optional(env, cause));
        Call::current()->resultOwnsCause(cause);
        return value;
    };
    if (!peer)
        return finish(nullptr);
    return publishPeer(env, std::move(peer), [&](jlong handle) {
        return finish(
            construct(env, "rgn/internal/jni/navigation/plan/NativePlan", "(J)V", handle));
    });
}
bool instance(JNIEnv& env, jobject value, jclass type) {
    required(env, value);
    const bool result = env.IsInstanceOf(value, type);
    pending(env);
    return result;
}
std::pmr::vector<rgn::MovementPhase> phases(JNIEnv& env,
                                            jobject input,
                                            std::size_t maximum,
                                            rgn::WorkBudget& work,
                                            std::pmr::memory_resource& memory) {
    Sequence list(env);
    const auto count = list.count(input);
    require(count >= 0);
    require(static_cast<std::size_t>(count) <= maximum, MovementStatus::phaseLimit);
    require(work.consume(static_cast<std::size_t>(count)), MovementStatus::workLimit);
    const auto type =
        checked(env, env.FindClass("rgn/internal/jni/movement/NativePreparation$Phase"));
    const auto goal =
        checked(env, env.FindClass("rgn/movement/preparation/MovementPreparation$Goal"));
    const auto endpoint =
        checked(env, env.FindClass("rgn/movement/preparation/MovementPreparation$Endpoint"));
    const auto query =
        checked(env, env.FindClass("rgn/movement/preparation/MovementPreparation$Query"));
    std::pmr::vector<rgn::MovementPhase> result(&memory);
    result.reserve(count);
    // P descriptors: O(P) conversion/work/bounded PMR, O(1) local references per
    // row. Each entry shares its actual model. Model programs, the prepared
    // sequence and VM/allocator controls have distinct owners and quotas.
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(input, index);
        requireInstance(env, row, type);
        Record value(env, row);
        const auto model = value.object("model", "Lrgn/internal/jni/movement/NativeModel;");
        const auto target =
            value.object("target", "Lrgn/movement/preparation/MovementPreparation$Target;");
        rgn::MovementPhase phase{
            readPeer<ModelPeer>(env, model, "rgn/internal/jni/movement/NativeModel").model,
            {},
            value.number("duration"),
            {}};
        if (instance(env, target, endpoint)) {
            Record selected(env, target);
            phase.endpoint = readState(env, selected.object("state", "Lrgn/movement/State;"));
        } else if (instance(env, target, query)) {
            Record selected(env, target);
            phase.target =
                rgn::MovementEndpointQuery{std::bit_cast<std::uint64_t>(selected.wide("id"))};
        } else
            require(instance(env, target, goal));
        result.push_back(std::move(phase));
    }
    require(list.count(input) == count);
    return result;
}
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativePreparation_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] { return generated::copyValue(*env, movement::controls()); });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativePreparation_prepareValue(JNIEnv* env,
                                                              jclass,
                                                              jobject declaration,
                                                              jobject declaredPhases,
                                                              jobject world,
                                                              jlong declaredBytes) {
    return invoke<jobject>(*env, [&] {
        Record input(*env, declaration);
        Record limits(
            *env, input.object("limits", "Lrgn/movement/preparation/MovementPreparation$Limits;"));
        const auto version =
            movement::readRevision(*env, input.object("request", "Lrgn/support/Revision;"));
        const auto bounds = movement::controls();
        const auto endpoints =
            input.object("endpoints", "Lrgn/movement/preparation/MovementEndpointQueries;");
        const auto planBytes = bounds.planBytes + (endpoints ? bounds.endpointBytes : 0);
        rgn::QuotaResource conversion(navigation::size(limits.wide("conversionBytes")),
                                      *std::pmr::new_delete_resource());
        std::unique_ptr<navigation::PlanPeer> plan;
        rgn::MovementSequenceStatistics stats{};
        rgn::MovementRefusal refusal{};
        const auto finish = [&](rgn::MovementStatus detail) {
            const auto* sequence = plan ? plan->prepared() : nullptr;
            auto copied = movement::facts(*env,
                                          detail,
                                          refusal,
                                          version,
                                          stats,
                                          sequence,
                                          plan ? plan->work.used() : 0,
                                          conversion.peak(),
                                          planBytes,
                                          navigation::size(declaredBytes));
            return movement::publish(
                *env, copied, detail == rgn::MovementStatus::ready ? std::move(plan) : nullptr);
        };
        try {
            movement::require(navigation::size(declaredBytes) >= bounds.inputBytes
                                  && navigation::size(declaredBytes)
                                         <= navigation::size(limits.wide("maximumWireBytes")),
                              rgn::MovementStatus::memoryLimit);
            movement::require(planBytes <= navigation::size(limits.wide("maximumPlanBytes")),
                              rgn::MovementStatus::memoryLimit);
            movement::require(bounds.callbackBytes
                                  <= navigation::size(limits.wide("maximumCallbackWireBytes")),
                              rgn::MovementStatus::memoryLimit);
            Record parameters(
                *env, input.object("settings", "Lrgn/movement/preparation/PreparationSettings;"));
            const auto position = parameters.number("positionError"),
                       velocity = parameters.number("velocityError"),
                       time = parameters.number("timeError"),
                       step = parameters.number("maximumStep");
            movement::require(std::isfinite(position) && position >= 0 && std::isfinite(velocity)
                              && velocity >= 0 && std::isfinite(time) && time >= 0
                              && std::isfinite(step) && step > 0);
            auto current = std::make_shared<movement::World>(*env, world);
            // The public sequence API has distinct retained and scratch caps,
            // no aggregate plan-PMR cap. Their lifetimes overlap: retained data
            // plus at most one preparation/junction/sampling workspace. Derive
            // this O(1) structural upper bound, with checked addition; do not
            // apply the retained-only cap to both or renew any component grant.
            // Fixed controls, shared model payloads and allocator/VM costs differ.
            const auto retainedBytes = navigation::size(limits.wide("sequenceBytes"));
            const auto scratchBytes =
                std::max({navigation::size(limits.wide("sequenceScratchBytes")),
                          navigation::size(limits.wide("checkBytes")),
                          navigation::size(limits.wide("samplingBytes"))});
            movement::require(retainedBytes
                                  <= std::numeric_limits<std::size_t>::max() - scratchBytes,
                              rgn::MovementStatus::memoryLimit);
            plan = std::make_unique<navigation::PlanPeer>(
                current, navigation::size(limits.wide("work")), retainedBytes + scratchBytes);
            std::unique_ptr<rgn::MovementEndpointQueries> queries;
            if (endpoints) {
                auto selected = std::make_unique<movement::EndpointQueries>(*env, endpoints);
                const auto revision = selected->revision();
                movement::require(!Call::current()->failed(), rgn::MovementStatus::callbackFailure);
                movement::require(revision.identity && revision.revision);
                queries = std::move(selected);
            }
            auto converted = movement::phases(
                *env,
                declaredPhases,
                std::min(navigation::size(limits.wide("maximumPhases")),
                         (navigation::size(limits.wide("maximumWireBytes")) - bounds.inputBytes)
                             / bounds.phaseBytes),
                plan->work,
                conversion);
            movement::require(
                converted.size()
                    == (navigation::size(declaredBytes) - bounds.inputBytes) / bounds.phaseBytes
                && (navigation::size(declaredBytes) - bounds.inputBytes) % bounds.phaseBytes == 0);
            const rgn::MovementChecks checks(
                navigation::size(limits.wide("checkBytes")), position, velocity);
            const rgn::MovementExecutionSettings settings(
                position, velocity, time, step, navigation::size(limits.wide("samplingBytes")));
            auto prepared =
                rgn::MovementSequenceBuilder()
                    .phases(converted)
                    .checks(checks)
                    .limits({navigation::size(limits.wide("maximumPhases")),
                             navigation::size(limits.wide("sequenceScratchBytes")),
                             navigation::size(limits.wide("sequenceBytes"))})
                    .prepare(
                        {movement::readState(*env, input.object("start", "Lrgn/movement/State;")),
                         movement::readState(*env, input.object("goal", "Lrgn/movement/State;")),
                         {std::bit_cast<std::uint64_t>(input.wide("body"))}},
                        current->value(),
                        queries.get(),
                        version,
                        plan->work,
                        plan->memory);
            stats = prepared.statistics;
            refusal = prepared.refusal;
            auto detail = current->outcome(prepared.status);
            if (detail == rgn::MovementStatus::allocationFailure && plan->memory.exhausted())
                detail = rgn::MovementStatus::memoryLimit;
            if (detail == rgn::MovementStatus::ready && prepared.sequence)
                plan->direct.emplace(navigation::PlanPeer::DirectPreparation{
                    std::move(queries), std::move(prepared.sequence), checks, settings});
            else if (prepared.sequence)
                prepared.sequence.reset();
            if (detail != rgn::MovementStatus::ready)
                stats.residentBytes = stats.controlBytes = 0;
            return finish(detail);
        } catch (const movement::Refusal& error) {
            return finish(error.status);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(rgn::MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            return finish(rgn::MovementStatus::allocationFailure);
        }
    });
}
