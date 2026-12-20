// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_host.h"
#include "action_values.h"
#include "condition_source.h"
#include "observation.h"
#include "scoped_input.h"
#include "../movement/values.h"
#include "../navigation/execution/stop.h"
#include "../navigation/profile/profile.h"
#include "../support/text.h"
#include "rgn_internal_jni_mission_NativeRobotCallbacks.h"
#include <cmath>

namespace rgn_java::jni::mission {
namespace {
using Status = rgn::DecisionStatus;

rgn::RobotEndpoint readEndpoint(JNIEnv& env, jobject value) {
    Record input(env, value);
    rgn::RobotEndpoint result{
        movement::readState(env, input.object("state", "Lrgn/movement/State;")), {}};
    if (const auto domain = optionalValue(env, input.object("domain", "Ljava/util/Optional;"))) {
        constexpr char type[] = "rgn/navigation/context/NavigationSourceComposition$Domain";
        constexpr char signature[] = "Lrgn/navigation/context/NavigationSourceComposition$Domain;";
        if (enumMatches(env, domain, type, "GROUND", signature))
            result.domain = rgn::NavigationSourceDomain::ground;
        else if (enumMatches(env, domain, type, "VOLUME", signature))
            result.domain = rgn::NavigationSourceDomain::volume;
        else
            throw std::invalid_argument("Unknown Robot navigation domain");
    }
    return result;
}

rgn::NavigationSessionRevisions revisions(JNIEnv& env, jobject value) {
    Record input(env, value);
    constexpr char signature[] = "Lrgn/support/Revision;";
    return {movement::readRevision(env, input.object("source", signature)),
            movement::readRevision(env, input.object("graph", signature)),
            movement::readRevision(env, input.object("request", signature))};
}

Status movementRefusal(rgn::MovementStatus detail) noexcept {
    switch (detail) {
        case rgn::MovementStatus::workLimit:
            return Status::workLimit;
        case rgn::MovementStatus::memoryLimit:
            return Status::memoryLimit;
        case rgn::MovementStatus::allocationFailure:
            return Status::allocationFailure;
        case rgn::MovementStatus::callbackFailure:
            return Status::callbackFailure;
        case rgn::MovementStatus::invalidSettings:
        case rgn::MovementStatus::invalidInput:
            return Status::invalidInput;
        case rgn::MovementStatus::missingData:
        case rgn::MovementStatus::stale:
            return Status::waitingForObservation;
        default:
            return Status::refused;
    }
}

std::optional<rgn::RobotStoppedStart>
readStopped(JNIEnv& env, jobject value, rgn::WorkContext& context) {
    if (!value)
        return {};
    Record stopped(env, value);
    const auto proof = stopped.object("proof", "Lrgn/navigation/execution/NavigationStop;");
    const auto type =
        checked(env, env.FindClass("rgn/internal/jni/navigation/execution/BoundStop"));
    const auto borrow = checked(
        env,
        env.GetStaticMethodID(
            type,
            "borrowProof",
            "(Lrgn/navigation/execution/NavigationStop;)Lrgn/internal/jni/navigation/execution/NativeStop;"));
    const auto native = checked(env, env.CallStaticObjectMethod(type, borrow, proof));
    const auto captured = readPeer<navigation::execution::StopPeer>(
                              env, native, "rgn/internal/jni/navigation/execution/NativeStop")
                              .stop();
    return rgn::RobotStoppedStart{captured, readConnector(env, stopped, context)};
}

template <class Result, class Convert>
Result readHost(const CallbackDispatch& dispatch, QueryScope& scope, Convert&& convert) {
    const Result failure{Status::callbackFailure, {}};
    auto result = dispatch.call(failure, [&](JNIEnv& env, jclass type, jobject callback) -> Result {
        try {
            return convert(env, type, callback);
        } catch (Status status) {
            return {status, {}};
        } catch (const TextError& error) {
            return {error.failure == TextFailure::workLimit     ? Status::workLimit
                    : error.failure == TextFailure::memoryLimit ? Status::memoryLimit
                                                                : Status::invalidInput,
                    {}};
        } catch (const navigation::detail::PermissionRefusal& error) {
            return {movementRefusal(error.detail), {}};
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return {Status::memoryLimit, {}};
        } catch (const std::bad_alloc&) {
            pending(env);
            return {Status::allocationFailure, {}};
        }
    });
    if (const auto refused = queryRefusal(scope))
        return {*refused, {}};
    return result;
}
}

std::optional<rgn::NavigationStopConnector>
readConnector(JNIEnv& env, Record& stopped, rgn::WorkContext& context) {
    if (const auto connector =
            optionalValue(env, stopped.object("connector", "Ljava/util/Optional;"))) {
        Record input(env, connector);
        const auto duration = input.number("duration");
        if (!std::isfinite(duration) || duration <= 0)
            throw Status::invalidInput;
        const auto profileValue =
            input.object("profile", "Lrgn/navigation/profile/NavigationProfile;");
        const auto profileType =
            checked(env, env.FindClass("rgn/internal/jni/navigation/profile/BoundProfile"));
        const auto profileMethod = checked(
            env,
            env.GetStaticMethodID(
                profileType,
                "borrowProfile",
                "(Lrgn/navigation/profile/NavigationProfile;)Lrgn/internal/jni/navigation/profile/NativeProfile;"));
        const auto owner =
            checked(env, env.CallStaticObjectMethod(profileType, profileMethod, profileValue));
        const auto& configuration =
            readPeer<profile::ProfilePeer>(
                env, owner, "rgn/internal/jni/navigation/profile/NativeProfile")
                .value.configuration;
        const auto key =
            readText(env,
                     static_cast<jstring>(input.object("movement", "Ljava/lang/String;")),
                     size(stopped.wide("maximumConnectorKeyBytes")),
                     &context.work,
                     context.memory);
        const auto model =
            profile::findModel(configuration, {key.data(), key.size()}, context.work);
        if (!model.model)
            throw movementRefusal(model.status);
        return rgn::NavigationStopConnector{model.model, duration};
    }
    return {};
}

RobotHost::RobotHost(JNIEnv& env,
                     jobject callback,
                     std::optional<rgn::NavigationConfiguration> configuration,
                     std::size_t maximumBytes)
    : maximumBytes_(maximumBytes), transport_(maximumBytes),
      configuration_(std::move(configuration)),
      dispatch_(env, callback, "rgn/internal/jni/mission/NativeRobotCallbacks", 128),
      read_(observationMethod(env, dispatch_)),
      navigation_(dispatch_.method(
          env,
          "navigation",
          "(Lrgn/mission/RobotHost;Lrgn/mission/MissionAction$Order;JJ)Lrgn/mission/RobotHost$NavigationInput;")),
      following_(dispatch_.method(
          env,
          "following",
          "(Lrgn/mission/RobotHost;Lrgn/mission/MissionAction$Order;Lrgn/support/Revision;JJ)Lrgn/internal/jni/mission/NativeRobotCallbacks$FollowingInput;")) {
}

void RobotHost::begin() noexcept {
    transport_.begin();
    const auto live = live_.lock();
    if (live)
        live->reset();
    else
        live_.reset();
    const auto snapshot = snapshot_.lock();
    if (snapshot && snapshot != live)
        snapshot->reset();
    else if (!snapshot)
        snapshot_.reset();
}

void RobotHost::releaseFollowingInput() noexcept {
    prepared_.reset();
}

std::shared_ptr<movement::World> RobotHost::liveWorld() const noexcept {
    return live_.lock();
}

rgn::ConditionReading RobotHost::read(rgn::PredicateId predicate,
                                      const rgn::MissionObservationView& view,
                                      rgn::WorkContext& context) {
    return readObservation(dispatch_, read_, predicate, view, context);
}

rgn::RobotNavigationInput RobotHost::resolveNavigation(const rgn::MissionActionOrder& order,
                                                       rgn::MovementBody body,
                                                       rgn::WorkContext& context) {
    QueryScope scope(context);
    return readHost<rgn::RobotNavigationInput>(
        dispatch_,
        scope,
        [&](JNIEnv& env, jclass type, jobject callback) -> rgn::RobotNavigationInput {
            const auto reply = env.CallStaticObjectMethod(type,
                                                          navigation_,
                                                          callback,
                                                          actionOrder(env, order),
                                                          std::bit_cast<jlong>(body.value),
                                                          scope.token());
            pending(env);
            if (const auto refused = queryRefusal(scope))
                return {*refused, {}};
            Record response(env, reply);
            const auto result =
                readStatus(env, response.object("status", "Lrgn/mission/MissionStatus;"));
            if (result != Status::ready)
                return {result, {}};
            Record route(env, optionalValue(env, response.object("route", "Ljava/util/Optional;")));
            auto initial =
                readEndpoint(env, route.object("initial", "Lrgn/mission/RobotHost$Endpoint;"));
            auto goal = readEndpoint(env, route.object("goal", "Lrgn/mission/RobotHost$Endpoint;"));
            auto stopped = readStopped(
                env, optionalValue(env, route.object("stopped", "Ljava/util/Optional;")), context);
            constexpr char worldSignature[] = "Lrgn/movement/MovementWorld;";
            const auto current = route.object("world", worldSignature);
            const auto planning = route.object("snapshot", worldSignature);
            required(env, current);
            required(env, planning);
            // One or two O(1) adapters under the transport PMR. Sharing an
            // identical Java world saves a second adapter and callback root.
            // Host objects, VM roots and existing World internals are separate.
            const std::pmr::polymorphic_allocator<movement::World> allocator(&transport_);
            auto live = std::allocate_shared<movement::World>(allocator, env, current);
            auto snapshot = env.IsSameObject(current, planning)
                                ? live
                                : std::allocate_shared<movement::World>(allocator, env, planning);
            if (Call::current()->failed())
                return {Status::callbackFailure, {}};
            live_ = live;
            snapshot_ = snapshot;
            return {
                Status::ready,
                rgn::RobotNavigationRequest{
                    movement::shareWorld(live),
                    movement::shareWorld(snapshot),
                    movement::readObservation(
                        env, route.object("observation", "Lrgn/movement/Observation;")),
                    initial,
                    goal,
                    revisions(env, route.object("revisions", "Lrgn/mission/RobotHost$Revisions;")),
                    std::bit_cast<std::uint64_t>(route.wide("executionIdentity")),
                    std::move(stopped),
                    regionalRoute(
                        env,
                        optionalValue(env, route.object("regional", "Ljava/util/Optional;")),
                        body,
                        live->value())}};
        });
}

rgn::RobotFollowingInput RobotHost::resolveFollowing(const rgn::MissionActionOrder& order,
                                                     const rgn::MovementSequence& sequence,
                                                     rgn::WorkContext& context) {
    ScopedInput scope(sequence, context);
    return readHost<rgn::RobotFollowingInput>(
        dispatch_,
        scope.query,
        [&](JNIEnv& env, jclass type, jobject callback) -> rgn::RobotFollowingInput {
            const auto reply =
                env.CallStaticObjectMethod(type,
                                           following_,
                                           callback,
                                           actionOrder(env, order),
                                           movement::revision(env, sequence.revision()),
                                           static_cast<jlong>(sequence.phases().size()),
                                           scope.query.token());
            pending(env);
            if (const auto refused = queryRefusal(scope.query))
                return {*refused, {}};
            Record response(env, reply);
            const auto result =
                readStatus(env, response.object("status", "Lrgn/mission/MissionStatus;"));
            const auto value =
                optionalValue(env, response.object("following", "Ljava/util/Optional;"));
            if (result != Status::ready || !value)
                return {result, {}};
            if (!configuration_)
                return {Status::invalidInput, {}};
            Record input(env, value);
            const auto chosen =
                optionalValue(env, input.object("registry", "Ljava/util/Optional;"));
            const auto state =
                chosen ? readPeer<steering::RegistryPeer>(
                             env, chosen, "rgn/internal/jni/motion/steering/NativeRegistry")
                             .state
                       : nullptr;
            prepared_.emplace(navigation::following::readInput(env,
                                                               *configuration_,
                                                               &sequence,
                                                               state,
                                                               input,
                                                               maximumBytes_,
                                                               context.work,
                                                               transport_,
                                                               transport_));
            return {Status::ready, prepared_->view()};
        });
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobotCallbacks_phaseValue(
    JNIEnv* env, jclass, jlong token, jlong index) {
    using namespace rgn_java::jni;
    return invokeValue<jobject>(*env, [&]() -> jobject {
        auto* scope = mission::ScopedInput<rgn::MovementSequence>::find(*env, token);
        if (!scope)
            return nullptr;
        const bool valid =
            index >= 0 && static_cast<std::uint64_t>(index) < scope->value.phases().size();
        // O(1) native look-up and one spent credit, with no record retained
        // after returning a copied phase. VM allocation costs are separate.
        if (!valid || !scope->query.context().work.consume(1))
            return optional(*env, nullptr);
        return navigation::preparedPhase(*env, &scope->value, static_cast<std::size_t>(index));
    });
}
