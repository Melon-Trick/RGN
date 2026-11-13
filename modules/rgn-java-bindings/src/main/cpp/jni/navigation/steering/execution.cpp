// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner.h"
#include "../../motion/steering/detail/request.h"
#include "../../movement/model.h"
#include "../../movement/values.h"
#include "../profile/profile.h"
#include "../../support/text.h"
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
             Facts& facts,
             Function&& function) {
    owner.begin();
    facts.before = owner.work.used();
    Record bounded(env, limits);
    rgn::QuotaResource conversion(size(bounded.wide("maximumBytes")), owner.memory);
    try {
        const auto selected =
            readPeer<movement::ModelPeer>(env, model, "rgn/internal/jni/movement/NativeModel")
                .model;
        Record attempt(env, input);
        const auto observed = movement::readObservation(
            env, attempt.object("observed", "Lrgn/movement/Observation;"));
        const auto duration = attempt.number("duration");
        const auto permit = boundary(env, attempt);
        if (auto* world = owner.capable()) {
            steering::Request request(
                env,
                attempt.object("input", "Lrgn/internal/jni/motion/steering/NativeInputs$Request;"),
                owner.configuration,
                *world,
                observed,
                duration,
                limits,
                owner.work,
                conversion,
                owner.memory,
                facts.branch);
            facts.native =
                function(*world, selected, request.value(), observed, duration, permit, attempt);
        } else
            facts.capability = rgn::MovementStatus::unsupported;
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
        navigation::reserveLocals(*env);
        local::Facts facts;
        std::unique_ptr<local::Peer> owner;
        Record bounded(*env, limits);
        if (navigation::size(bounded.wide("maximumHandleBytes")) < local::Peer::handleBytes())
            facts.resource = rgn::MovementStatus::memoryLimit;
        else {
            const auto configuration =
                readPeer<rgn_java::jni::profile::ProfilePeer>(
                    *env, profile, "rgn/internal/jni/navigation/profile/NativeProfile")
                    .value.configuration;
            auto state = readPeer<steering::RegistryPeer>(
                             *env, registry, "rgn/internal/jni/motion/steering/NativeRegistry")
                             .state;
            Record input(*env, attempt);
            const auto observed = movement::readObservation(
                *env, input.object("observed", "Lrgn/movement/Observation;"));
            owner = std::make_unique<local::Peer>(configuration,
                                                  std::move(state),
                                                  std::make_shared<movement::World>(*env, world),
                                                  observed.body,
                                                  navigation::size(bounded.wide("work")),
                                                  navigation::size(bounded.wide("maximumBytes")));
            local::prepare(*env,
                           *owner,
                           model,
                           attempt,
                           inputs,
                           facts,
                           [&](auto& capable,
                               const auto& selected,
                               const auto& request,
                               const auto& observation,
                               double duration,
                               auto permit,
                               auto& values) {
                               auto builder = owner->builder();
                               return builder.buildSteeringExecution(
                                   owner->value,
                                   capable,
                                   selected,
                                   owner->registry->value,
                                   request,
                                   observation,
                                   duration,
                                   movement::readRevision(
                                       *env, values.object("execution", "Lrgn/support/Revision;")),
                                   owner->work,
                                   owner->memory,
                                   nullptr,
                                   permit);
                           });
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
            committed ? publishPeer(
                            *env,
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
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_steering_NativeSteeringExecution_continueValue(
    JNIEnv* env, jclass, jlong handle, jobject model, jobject next, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        auto& owner = local::peer(handle);
        local::Facts facts;
        std::optional<rgn::ExecutionProposal> proposal;
        local::prepare(*env,
                       owner,
                       model,
                       next,
                       limits,
                       facts,
                       [&](auto& world,
                           const auto& selected,
                           const auto& request,
                           const auto& observed,
                           double duration,
                           auto permit,
                           auto&) {
                           auto builder = owner.builder();
                           auto result = builder.continueSteeringExecution(*owner.value,
                                                                           world,
                                                                           selected,
                                                                           owner.registry->value,
                                                                           request,
                                                                           observed,
                                                                           duration,
                                                                           nullptr,
                                                                           permit);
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
    });
}
