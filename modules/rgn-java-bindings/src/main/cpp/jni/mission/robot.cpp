// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_host.h"
#include "robot_values.h"
#include "action_delivery.h"
#include "action_values.h"
#include "declarations.h"
#include "observation.h"
#include "payload.h"
#include "../motion/avoidance/input.h"
#include "../movement/values.h"
#include "../navigation/context/context.h"
#include "../navigation/execution/stop.h"
#include "../navigation/execution/values.h"
#include "../navigation/profile/profile.h"
#include "rgn_internal_jni_mission_NativeRobot.h"

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;

class RobotOwner {
public:
    RobotOwner(std::shared_ptr<RobotHost> host, rgn::Robot robot)
        : host_(std::move(host)), robot_(std::move(robot)) {}

    rgn::Robot& robot() noexcept {
        return robot_;
    }

    RobotHost& host() noexcept {
        return *host_;
    }

    ActionDelivery<rgn::RobotActionPoll>& actions() noexcept {
        return actions_;
    }

private:
    // The Robot releases the session and its adapted worlds before their
    // transport resource. No world, callback loan or motion owner escapes.
    std::shared_ptr<RobotHost> host_;
    rgn::Robot robot_;
    ActionDelivery<rgn::RobotActionPoll> actions_;
};

jobject openRobot(JNIEnv& env, Status status, std::unique_ptr<RobotOwner> owner = {}) {
    auto& call = *Call::current();
    const auto cause = call.cause();
    const auto make = [&](jobject value) {
        return construct(env,
                         "rgn/mission/Robot$Open",
                         "(Lrgn/mission/MissionStatus;Ljava/util/Optional;Ljava/util/Optional;)V",
                         mission::status(env, status),
                         optional(env, value),
                         optional(env, cause));
    };
    const auto result =
        owner ? publishPeer(env,
                            std::move(owner),
                            [&](jlong handle) {
                                return make(construct(
                                    env, "rgn/internal/jni/mission/NativeRobot", "(J)V", handle));
                            })
              : make(nullptr);
    call.resultOwnsCause(cause);
    return result;
}

rgn::RobotLimits readLimits(JNIEnv& env, Record& input) {
    return {
        readInstanceLimits(env, input.object("mission", "Lrgn/mission/MissionInstance$Limits;")),
        size(input.wide("maximumBytes")),
        size(input.wide("maximumNavigationActions")),
        size(input.wide("maximumHostScratchBytes")),
        static_cast<std::uint64_t>(input.wide("planningCredits")),
        static_cast<std::uint64_t>(input.wide("executionCredits")),
        static_cast<std::uint64_t>(input.wide("planningStepsPerPoll"))};
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_open(JNIEnv* env,
                                                                         jclass,
                                                                         jlong owner,
                                                                         jlong body,
                                                                         jobject machine,
                                                                         jobject profileValue,
                                                                         jobject contextValue,
                                                                         jobject host,
                                                                         jlong resource,
                                                                         jobjectArray actions,
                                                                         jobject options,
                                                                         jlong credits,
                                                                         jlong time) {
    return invoke<jobject>(*env, [&] {
        if (!machine || !host)
            return openRobot(*env, Status::invalidInput);
        Record limits(*env, options);
        const auto configured = readLimits(*env, limits);
        DeclarationInput input(static_cast<std::uint64_t>(credits),
                               size(limits.wide("maximumInputBytes")));
        const auto declared = input.read<rgn::MissionActionId>(
            *env, actions, configured.maximumNavigationActions, [](JNIEnv& env, jobject action) {
                return rgn::MissionActionId{readId(env, action)};
            });
        if (!declared)
            return openRobot(*env, input.status());
        const auto& stateMachine = readPeer<rgn::StateMachine>(
            *env, machine, "rgn/internal/jni/mission/NativeStateMachine");
        rgn::RobotBuilder builder(std::bit_cast<std::uint64_t>(owner),
                                  {std::bit_cast<std::uint64_t>(body)});
        std::optional<rgn::NavigationConfiguration> configuration;
        if (profileValue) {
            const auto& captured =
                readPeer<profile::ProfilePeer>(
                    *env, profileValue, "rgn/internal/jni/navigation/profile/NativeProfile")
                    .value;
            configuration = captured.configuration;
            builder.usingProfile(captured);
        }
        if (contextValue)
            builder.in(readPeer<navigation::ContextPeer>(
                           *env, contextValue, "rgn/internal/jni/navigation/context/NativeContext")
                           .value);
        auto bridge = std::make_shared<RobotHost>(
            *env, host, std::move(configuration), size(limits.wide("maximumTransportBytes")));
        auto result = builder.mission(stateMachine)
                          .host(bridge)
                          .navigationActions(*declared, {std::bit_cast<std::uint64_t>(resource)})
                          .open(configured, input.context(), rgn::MissionTime{time});
        if (!result.robot)
            return openRobot(*env, result.status);
        return openRobot(*env,
                         result.status,
                         std::make_unique<RobotOwner>(std::move(bridge), std::move(*result.robot)));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_stateValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    return invoke<jobject>(*env,
                           [&] { return stateId(*env, peer<RobotOwner>(handle).robot().state()); });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_postValue(
    JNIEnv* env, jclass, jlong handle, jobject event, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return postStatus(*env,
                          peer<RobotOwner>(handle).robot().post(readEvent(*env, event), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_factValue(
    JNIEnv* env, jclass, jlong handle, jlong id, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return factReading(
            *env, peer<RobotOwner>(handle).robot().fact({std::bit_cast<std::uint64_t>(id)}, work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_setFactValue(
    JNIEnv* env, jclass, jlong handle, jobject write, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return status(*env, peer<RobotOwner>(handle).robot().setFact(readWrite(*env, write), work));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_advanceValue(
    JNIEnv* env, jclass, jlong handle, jlong time, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        if (owner.actions().awaitingOrder())
            throw std::logic_error("Robot action order must be retrieved before advancing");
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        return stepValue(*env, owner.robot().advance(rgn::MissionTime{time}, context));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_nextActionValue(JNIEnv* env,
                                                                                    jclass,
                                                                                    jlong handle,
                                                                                    jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        return owner.actions().next(
            [&] {
                owner.host().begin();
                auto value = owner.robot().nextAction(context);
                owner.host().releaseFollowingInput();
                return value;
            },
            [&](const auto& value) { return robotActionPoll(*env, value); });
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_changeValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jobject value, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        if (owner.actions().awaitingOrder())
            return status(*env, Status::refused);
        auto& robot = owner.robot();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        switch (operation) {
            case rgn_internal_jni_mission_NativeRobot_RECEIVE:
                return status(*env, robot.receiveAction(readActionReceipt(*env, value), work));
            case rgn_internal_jni_mission_NativeRobot_CANCEL:
                return status(*env, robot.cancelAction(work));
            case rgn_internal_jni_mission_NativeRobot_RESUME:
                return status(*env, robot.resumeAction(work));
        }
        throw std::invalid_argument("Unknown Robot action operation");
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_navigationValue(JNIEnv* env,
                                                                                    jclass,
                                                                                    jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& robot = peer<RobotOwner>(handle).robot();
        const auto current = robot.navigation();
        return optional(*env, current ? robotNavigation(*env, robot, *current) : nullptr);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_stoppedValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto proof = peer<RobotOwner>(handle).robot().stopped();
        return navigation::execution::captureStop(
            *env,
            proof ? std::optional<navigation::execution::StopProof>{*proof} : std::nullopt,
            size(maximumBytes));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_pendingValue(JNIEnv* env,
                                                                                 jclass,
                                                                                 jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto* pending = peer<RobotOwner>(handle).robot().pendingMovement();
        navigation::reserveLocals(*env);
        return optional(*env, pending ? navigation::execution::command(*env, *pending) : nullptr);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_samplesValue(
    JNIEnv* env, jclass, jlong handle, jlong sequence, jobject source, jobject limits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        owner.host().begin();
        const auto world = owner.host().liveWorld();
        return navigation::execution::samples(*env,
                                              world ? &world->value() : nullptr,
                                              owner.robot().pendingMovement(),
                                              sequence,
                                              source,
                                              limits);
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeRobot_proposeValue(JNIEnv* env,
                                                       jclass,
                                                       jlong handle,
                                                       jobject observation,
                                                       jdouble step,
                                                       jlong credits,
                                                       jobject neighbors,
                                                       jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        auto& robot = owner.robot();
        owner.host().begin();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::RobotMovementProposal result{Status::ready, {}};
        try {
            const auto cap = size(maximumBytes);
            if (neighbors && cap < sizeof(rgn::AvoidancePhaseInput))
                return robotMovement(*env, robot, Status::memoryLimit, {});
            rgn::QuotaResource scratch(cap, *std::pmr::new_delete_resource());
            const avoidance::Input input(*env, neighbors, false, work, scratch);
            result = robot.proposeMovement(
                movement::readObservation(*env, observation), step, work, input.get());
        } catch (const avoidance::Refusal& refusal) {
            result.status = refusal.status == avoidance::Kind::stale ? Status::waitingForObservation
                                                                     : Status::invalidInput;
        } catch (const steering::Refusal& refusal) {
            result.status = refusal.status == rgn::SteeringStatus::workLimit ? Status::workLimit
                            : refusal.status == rgn::SteeringStatus::memoryLimit
                                ? Status::memoryLimit
                                : Status::invalidInput;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            result.status = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            result.status = Status::allocationFailure;
        }
        return robotMovement(
            *env,
            robot,
            result.status,
            result.proposal ? std::optional{result.proposal->update} : std::nullopt,
            result.proposal && result.proposal->command ? &*result.proposal->command : nullptr);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeRobot_receiveValue(
    JNIEnv* env, jclass, jlong handle, jobject value, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        owner.host().begin();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        auto result =
            owner.robot().receiveMovement(navigation::execution::readReceipt(*env, value), work);
        return robotMovement(*env, owner.robot(), result.status, std::move(result.update));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeRobot_destroyValue(JNIEnv* env,
                                                                              jclass,
                                                                              jlong handle) {
    invoke<jboolean>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle);
        const auto& robot = owner.robot();
        const auto current = robot.navigation();
        navigation::execution::requireReleased({current ? current->execution : std::nullopt,
                                                robot.arrival(),
                                                robot.pendingMovement()});
        if (robot.hasOutstandingAction())
            throw std::logic_error("Robot action receipts are still outstanding");
        delete &owner;
        return JNI_TRUE;
    });
}
