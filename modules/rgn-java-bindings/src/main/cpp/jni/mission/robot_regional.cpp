// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_host.h"
#include "action_values.h"
#include "condition_source.h"
#include "../movement/values.h"
#include "../navigation/regional/provider.h"
#include "../navigation/regional/topology.h"
#include "../support/optional_double.h"
#include <bit>

namespace rgn_java::jni::mission {
namespace {
const char* reasonName(rgn::RegionalDemandReason reason) {
    switch (reason) {
        case rgn::RegionalDemandReason::prefetch:
            return "PREFETCH";
        case rgn::RegionalDemandReason::preparationDue:
            return "PREPARATION_DUE";
        case rgn::RegionalDemandReason::brakingReserve:
            return "BRAKING_RESERVE";
    }
    throw std::invalid_argument("Unknown regional demand");
}

// The scoped Java query uses the native host grant. Do not publish a reply if
// a Java exception or a swallowed scratch/work failure invalidated the call.
template <class Operation>
bool regionalCall(const CallbackDispatch& dispatch, rgn::WorkContext& work, Operation operation) {
    QueryScope scope(work);
    const auto accepted = dispatch.call(false, [&](JNIEnv& env, jclass type, jobject host) {
        return operation(env, type, host, scope.token());
    });
    if (Call::current()->failed())
        throw JavaException{};
    return accepted && !queryRefusal(scope);
}
}

std::shared_ptr<const rgn::RobotRegionalRoute> RobotHost::regionalRoute(
    JNIEnv& env, jobject input, rgn::MovementBody body, const rgn::MovementWorld& world) {
    if (!input)
        return {};
    if (!configuration_)
        throw rgn::DecisionStatus::invalidInput;
    Record route(env, input);
    Record limits(env, route.object("limits", "Lrgn/mission/RobotRegional$Limits;"));
    const auto callbacks =
        checked(env, env.FindClass("rgn/internal/jni/navigation/regional/NativeRegionCallbacks"));
    const auto bind = checked(
        env,
        env.GetStaticMethodID(
            callbacks,
            "bindRoute",
            "(Lrgn/mission/RobotRegional$Route;)Lrgn/internal/jni/navigation/regional/NativeRegionCallbacks$RouteInput;"));
    const auto bound = checked(env, env.CallStaticObjectMethod(callbacks, bind, input));
    Record details(env, bound);
    const auto callbackBytes = size(limits.wide("maximumCallbackBytes"));
    // O(1) retained adapters, with no copied regions or parallel path. Robot
    // owns the world for the full lifetime of the provider and all windows.
    namespace regional = navigation::regional;
    auto provider = regional::captureProvider(env,
                                              bound,
                                              *configuration_,
                                              body,
                                              world,
                                              callbackBytes,
                                              size(limits.wide("maximumTransferBytes")),
                                              transport_);
    if (!provider)
        throw rgn::DecisionStatus::refused;
    auto topology = std::allocate_shared<regional::Topology>(
        std::pmr::polymorphic_allocator<regional::Topology>(&transport_),
        env,
        details.object("topology", "Lrgn/internal/jni/navigation/regional/PublicRegionalTopology;"),
        callbackBytes);
    demand_ = dispatch_.method(
        env, "request", "(Lrgn/mission/RobotHost;Lrgn/mission/RobotRegional$Demand;J)V");
    permit_ = dispatch_.method(
        env,
        "permit",
        "(Lrgn/mission/RobotHost;Lrgn/mission/RobotRegional$Handoff;J)Lrgn/support/Revision;");
    restart_ = dispatch_.method(
        env,
        "restart",
        "(Lrgn/mission/RobotHost;Lrgn/mission/RobotRegional$RestartKey;Lrgn/movement/Observation;J)Lrgn/mission/RobotRegional$Restart;");
    return std::allocate_shared<rgn::RobotRegionalRoute>(
        std::pmr::polymorphic_allocator<rgn::RobotRegionalRoute>(&transport_),
        rgn::RobotRegionalRoute{
            std::move(topology),
            std::move(provider),
            {std::bit_cast<std::uint64_t>(route.wide("initial"))},
            {std::bit_cast<std::uint64_t>(route.wide("destination"))},
            {size(limits.wide("maximumLookupBytes")), size(limits.wide("maximumLoadBytes"))},
            size(limits.wide("maximumMissingRetries")),
            route.number("guaranteedDeceleration"),
            route.number("responseTime"),
            route.number("preparationTime"),
            size(limits.wide("maximumRestarts"))});
}

void RobotHost::requestRegion(const rgn::RobotRegionalDemand& demand, rgn::WorkContext& work) {
    regionalCall(dispatch_, work, [&](JNIEnv& env, jclass type, jobject host, jlong token) {
        const auto value = construct(
            env,
            "rgn/mission/RobotRegional$Demand",
            "(Lrgn/mission/MissionAction$Ticket;JLrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/mission/RobotRegional$Reason;Ljava/util/OptionalDouble;)V",
            actionTicket(env, demand.ticket),
            std::bit_cast<jlong>(demand.body.value),
            movement::revision(env, demand.world),
            movement::revision(env, demand.topology),
            movement::revision(env, demand.region),
            enumValue(env,
                      "rgn/mission/RobotRegional$Reason",
                      reasonName(demand.priority.reason),
                      "Lrgn/mission/RobotRegional$Reason;"),
            optionalDouble(env, demand.priority.usefulTime));
        env.CallStaticVoidMethod(type, demand_, host, value, token);
        pending(env);
        return true;
    });
}

bool RobotHost::permitRegional(const rgn::RobotRegionalHandoff& handoff,
                               rgn::RobotRegionalPermit& permit,
                               rgn::WorkContext& work) {
    return regionalCall(dispatch_, work, [&](JNIEnv& env, jclass type, jobject host, jlong token) {
        const auto& renewal = handoff.renewal;
        const auto proof = renewal ? construct(env,
                                               "rgn/mission/RobotRegional$Renewal",
                                               "(Lrgn/support/Revision;JD)V",
                                               movement::revision(env, renewal->previous),
                                               std::bit_cast<jlong>(renewal->observationVersion),
                                               renewal->time)
                                   : nullptr;
        const auto value = construct(
            env,
            "rgn/mission/RobotRegional$Handoff",
            "(Lrgn/mission/MissionAction$Ticket;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/movement/State;JLjava/util/Optional;)V",
            actionTicket(env, handoff.ticket),
            movement::revision(env, handoff.execution),
            movement::revision(env, handoff.world),
            movement::revision(env, handoff.topology),
            movement::revision(env, handoff.current),
            movement::revision(env, handoff.successor),
            movement::state(env, handoff.frontier),
            std::bit_cast<jlong>(handoff.body),
            optional(env, proof));
        const auto identity = env.CallStaticObjectMethod(type, permit_, host, value, token);
        pending(env);
        if (!identity)
            return false;
        permit = {handoff, movement::readRevision(env, identity)};
        return true;
    });
}

bool RobotHost::restartRegional(const rgn::RobotRegionalRestartKey& key,
                                const rgn::MovementObservation& observed,
                                rgn::RobotRegionalRestart& reply,
                                rgn::WorkContext& work) {
    return regionalCall(dispatch_, work, [&](JNIEnv& env, jclass type, jobject host, jlong token) {
        const auto value = construct(
            env,
            "rgn/mission/RobotRegional$RestartKey",
            "(Lrgn/mission/MissionAction$Ticket;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;JJ)V",
            actionTicket(env, key.ticket),
            movement::revision(env, key.previous),
            movement::revision(env, key.world),
            movement::revision(env, key.topology),
            movement::revision(env, key.firstWindow),
            std::bit_cast<jlong>(key.destination.value),
            std::bit_cast<jlong>(key.observationVersion));
        const auto result = env.CallStaticObjectMethod(
            type, restart_, host, value, movement::observation(env, observed), token);
        pending(env);
        if (!result)
            return false;
        Record response(env, result);
        reply = {key,
                 {std::bit_cast<std::uint64_t>(response.wide("anchor"))},
                 readConnector(env, response, work),
                 std::bit_cast<std::uint64_t>(response.wide("executionIdentity"))};
        return true;
    });
}
}
