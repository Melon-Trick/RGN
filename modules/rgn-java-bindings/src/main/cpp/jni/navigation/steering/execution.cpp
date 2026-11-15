// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "model_input.h"
#include "steering_configuration.h"
#include "../../motion/steering/detail/request.h"
#include "../../motion/avoidance/input.h"
#include "../../movement/model.h"
#include "../../movement/values.h"
#include "../profile/profile.h"
#include "../../support/text.h"
#include <bit>
#include "rgn_internal_jni_navigation_steering_NativeSteeringExecution.h"

namespace rgn_java::jni::navigation::steering_execution {
namespace {
std::optional<rgn::SourceRevision> boundary(JNIEnv& env, Record& input) {
    const auto value = optionalValue(env, input.object("boundary", "Ljava/util/Optional;"));
    return value ? std::optional{movement::readRevision(env, value)} : std::nullopt;
}
template <class Function>
void prepare(JNIEnv& env,
             Peer& owner,
             jobject model,
             jobject input,
             jobject limits,
             jobject avoidanceInput,
             bool coordinated,
             Facts& facts,
             Function&& function) {
    owner.begin();
    facts.before = owner.work.used();
    Record bounded(env, limits);
    const auto conversionBytes = size(bounded.wide("maximumBytes"));
    rgn::QuotaResource conversion(conversionBytes, owner.memory);
    try {
        Record attempt(env, input);
        const auto observed = movement::readObservation(
            env, attempt.object("observed", "Lrgn/movement/Observation;"));
        const auto duration = attempt.number("duration");
        const auto inputBytes = size(bounded.wide("maximumInputBytes"));
        const bool standalone =
            std::holds_alternative<rgn::SteeringConfiguration>(owner.configuration);
        const auto readModel = [&](std::size_t available) {
            return resolveModel(
                env, owner, model, observed, available, conversionBytes, conversion);
        };
        auto selected = standalone ? ModelResolution{} : readModel(inputBytes);
        facts.inputBytes = selected.inputBytes;
        if (!standalone && !selected.creation.model) {
            facts.capability = selected.creation.status;
            facts.conversion = conversion.peak();
            return;
        }
        const auto permit = boundary(env, attempt);
        avoidance::Input phaseInput(env, avoidanceInput, coordinated, owner.work, conversion);
        if (auto* world = owner.capable()) {
            const auto* configured = owner.steeringSettings();
            if (!configured)
                throw steering::Refusal{rgn::SteeringStatus::invalidSettings};
            auto effective = *configured;
            const bool derive =
                !owner.value && standalone && bounded.flag("deriveCompositionSettings");
            steering::Request request(
                env,
                attempt.object("input", "Lrgn/internal/jni/motion/steering/NativeInputs$Request;"),
                effective,
                owner.choice(),
                *world,
                observed,
                duration,
                limits,
                owner.work,
                conversion,
                owner.memory,
                facts.branch,
                selected.inputBytes,
                derive ? &effective : nullptr,
                standalone);
            if (standalone) {
                // Publish the selected branch even if the remaining work
                // cannot decode its model. Both inputs debit the same wire cap.
                selected = readModel(inputBytes - request.inputBytes());
                request.reserveInputBytes(selected.inputBytes);
                facts.inputBytes = request.inputBytes();
                if (!selected.creation.model) {
                    facts.capability = selected.creation.status;
                    facts.conversion = conversion.peak();
                    return;
                }
            }
            if (derive) {
                if (bounded.flag("fixedPlaneResponse"))
                    effective.plane = configured->plane;
                if (bounded.flag("fixedRendezvousResponse"))
                    effective.rendezvousResponseTime = configured->rendezvousResponseTime;
                std::get<rgn::SteeringConfiguration>(owner.configuration).steering = effective;
            }
            facts.native = function(*world,
                                    selected.creation.model,
                                    request.value(),
                                    observed,
                                    duration,
                                    permit,
                                    attempt,
                                    phaseInput.get());
            // O(1) reporting includes any acquisition performed during function().
            facts.inputBytes = request.inputBytes();
        } else
            facts.capability = rgn::MovementStatus::unsupported;
    } catch (const avoidance::Refusal&) {
        facts.input = rgn::SteeringStatus::invalidInput;
    } catch (const steering::Refusal& error) {
        facts.input = error.status;
    } catch (const TextError& error) {
        facts.input = error.failure == TextFailure::workLimit ? rgn::SteeringStatus::workLimit
                      : error.failure == TextFailure::memoryLimit
                          ? rgn::SteeringStatus::memoryLimit
                          : rgn::SteeringStatus::invalidInput;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        facts.resource = rgn::MovementStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        facts.resource = rgn::MovementStatus::allocationFailure;
    }
    facts.conversion = conversion.peak();
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
namespace local = rgn_java::jni::navigation::steering_execution;
namespace movement = rgn_java::jni::movement;
namespace steering = rgn_java::jni::steering;
namespace rgn_java::jni::navigation::steering_execution {
namespace {
jobject create(JNIEnv* env,
               jobject profile,
               jobject registry,
               jobject model,
               jobject world,
               jobject attempt,
               jobject limits,
               jobject inputs,
               jobject avoidanceInput,
               bool coordinated = false,
               jobject standalone = nullptr) {
    navigation::reserveLocals(*env);
    local::Facts facts;
    std::unique_ptr<local::Peer> owner;
    Record bounded(*env, limits);
    if (navigation::size(bounded.wide("maximumHandleBytes")) < local::Peer::handleBytes())
        facts.resource = rgn::MovementStatus::memoryLimit;
    else {
        try {
            std::optional<local::Configuration> configuration;
            if (standalone)
                configuration.emplace(
                    generated::readValue<rgn::SteeringConfiguration>(*env, standalone));
            else
                configuration.emplace(
                    readPeer<rgn_java::jni::profile::ProfilePeer>(
                        *env, profile, "rgn/internal/jni/navigation/profile/NativeProfile")
                        .value.configuration);
            std::shared_ptr<steering::RegistryState> state;
            if (registry)
                state = readPeer<steering::RegistryPeer>(
                            *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                            .state;
            Record input(*env, attempt);
            owner = std::make_unique<local::Peer>(
                std::move(*configuration),
                std::move(state),
                std::make_shared<movement::World>(*env, world),
                rgn::MovementBody{std::bit_cast<std::uint64_t>(input.wide("body"))},
                navigation::size(bounded.wide("work")),
                navigation::size(bounded.wide("maximumBytes")));
            local::prepare(
                *env,
                *owner,
                model,
                attempt,
                inputs,
                avoidanceInput,
                coordinated,
                facts,
                [&](auto& capable,
                    const auto& selected,
                    const auto& request,
                    const auto& observation,
                    double duration,
                    auto permit,
                    auto& values,
                    const rgn::AvoidancePhaseInput* phase) {
                    return owner->withBuilder([&](auto& builder, const auto&... standaloneInput) {
                        return builder.buildSteeringExecution(
                            owner->value,
                            standaloneInput...,
                            capable,
                            selected,
                            owner->registryValue(owner->registry),
                            request,
                            observation,
                            duration,
                            movement::readRevision(
                                *env, values.object("execution", "Lrgn/support/Revision;")),
                            owner->work,
                            owner->memory,
                            phase,
                            permit);
                    });
                });
        } catch (const profile::Refusal&) {
            facts.input = rgn::SteeringStatus::invalidSettings;
        }
    }
    const auto cause = Call::current()->cause();
    const bool committed = owner && owner->value;
    const auto reported = local::report(*env, owner.get(), facts, committed);
    const auto finish = [&](jobject value) {
        return construct(
            *env,
            "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Build",
            "(Lrgn/internal/jni/navigation/steering/NativeSteeringExecution$Report;Ljava/util/Optional;)V",
            reported,
            optional(*env, value));
    };
    // The unpublished initial slot is unstarted/free, without pending or host
    // effects. Rollback is safe until the ENTIRE Java graph is constructed.
    const auto result =
        committed
            ? publishPeer(*env,
                          std::move(owner),
                          [&](jlong address) {
                              return finish(construct(
                                  *env,
                                  "rgn/internal/jni/navigation/steering/NativeSteeringExecution",
                                  "(J)V",
                                  address));
                          })
            : finish(nullptr);
    Call::current()->resultOwnsCause(cause);
    return result;
}
jobject continued(JNIEnv* env,
                  jlong handle,
                  jobject model,
                  jobject next,
                  jobject limits,
                  jobject avoidanceInput,
                  bool coordinated = false) {
    navigation::reserveLocals(*env);
    auto& owner = local::peer(handle);
    auto registry = owner.registry;
    Record attempt(*env, next);
    const auto selectedRegistry =
        optionalValue(*env, attempt.object("registry", "Ljava/util/Optional;"));
    if (attempt.flag("integratedRegistry"))
        registry.reset();
    if (selectedRegistry)
        registry = readPeer<steering::RegistryPeer>(
                       *env, selectedRegistry, "rgn/internal/jni/motion/steering/NativeRegistry")
                       .state;
    // O(1) shared capture through this synchronous attempt; no map clone,
    // registry replacement or retained callback after the native phase binds.
    local::Facts facts;
    std::optional<rgn::ExecutionProposal> proposal;
    local::prepare(
        *env,
        owner,
        model,
        next,
        limits,
        avoidanceInput,
        coordinated,
        facts,
        [&](auto& world,
            const auto& selected,
            const auto& request,
            const auto& observed,
            double duration,
            auto permit,
            auto&,
            const rgn::AvoidancePhaseInput* phase) {
            auto result = owner.withBuilder([&](auto& builder, const auto&... standaloneInput) {
                return builder.continueSteeringExecution(*owner.value,
                                                         standaloneInput...,
                                                         world,
                                                         selected,
                                                         owner.registryValue(registry),
                                                         request,
                                                         observed,
                                                         duration,
                                                         phase,
                                                         permit);
            });
            proposal = std::move(result.proposal);
            return result.preparation;
        });
    const auto cause = Call::current()->cause();
    const auto view = navigation::execution::view(owner.value);
    const auto reported =
        local::report(*env, &owner, facts, proposal && proposal->command.has_value());
    const auto commands = navigation::execution::result(
        *env,
        view,
        proposal ? std::optional{proposal->update} : navigation::execution::current(view),
        proposal && proposal->command ? &*proposal->command : nullptr,
        false);
    const auto result = construct(
        *env,
        "rgn/internal/jni/navigation/steering/NativeSteeringExecution$Continued",
        "(Lrgn/internal/jni/navigation/steering/NativeSteeringExecution$Report;Lrgn/internal/jni/navigation/execution/NativeExecution$Result;)V",
        reported,
        commands);
    // Native transition is already adopted in the existing pending slot;
    // neither publication failure nor input failure creates/replaces a grant.
    Call::current()->resultOwnsCause(cause);
    return result;
}
}
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_createValue(JNIEnv* env,
                                                                              jclass,
                                                                              jobject profile,
                                                                              jobject registry,
                                                                              jobject model,
                                                                              jobject world,
                                                                              jobject attempt,
                                                                              jobject limits,
                                                                              jobject inputs) {
    return invoke<jobject>(*env, [&] {
        return local::create(
            env, profile, registry, model, world, attempt, limits, inputs, nullptr);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_createAvoidingValue(
    JNIEnv* env,
    jclass,
    jobject profile,
    jobject registry,
    jobject model,
    jobject world,
    jobject attempt,
    jobject limits,
    jobject inputs,
    jobject avoidanceInput) {
    return invoke<jobject>(*env, [&] {
        return local::create(
            env, profile, registry, model, world, attempt, limits, inputs, avoidanceInput);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_continueValue(
    JNIEnv* env, jclass, jlong handle, jobject model, jobject next, jobject limits) {
    return invoke<jobject>(
        *env, [&] { return local::continued(env, handle, model, next, limits, nullptr); });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_continueAvoidingValue(
    JNIEnv* env,
    jclass,
    jlong handle,
    jobject model,
    jobject next,
    jobject limits,
    jobject avoidanceInput) {
    return invoke<jobject>(
        *env, [&] { return local::continued(env, handle, model, next, limits, avoidanceInput); });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_createCoordinatedValue(
    JNIEnv* env,
    jclass,
    jobject profile,
    jobject registry,
    jobject model,
    jobject world,
    jobject attempt,
    jobject limits,
    jobject inputs,
    jobject avoidanceInput) {
    return invoke<jobject>(*env, [&] {
        return local::create(
            env, profile, registry, model, world, attempt, limits, inputs, avoidanceInput, true);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_continueCoordinatedValue(
    JNIEnv* env,
    jclass,
    jlong handle,
    jobject model,
    jobject next,
    jobject limits,
    jobject avoidanceInput) {
    return invoke<jobject>(*env, [&] {
        return local::continued(env, handle, model, next, limits, avoidanceInput, true);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_createStandaloneValue(
    JNIEnv* env,
    jclass,
    jobject configuration,
    jobject registry,
    jobject model,
    jobject world,
    jobject attempt,
    jobject limits,
    jobject inputs,
    jobject avoidanceInput,
    jboolean coordinated) {
    return invoke<jobject>(*env, [&] {
        required(*env, configuration);
        return local::create(env,
                             nullptr,
                             registry,
                             model,
                             world,
                             attempt,
                             limits,
                             inputs,
                             avoidanceInput,
                             coordinated,
                             configuration);
    });
}
