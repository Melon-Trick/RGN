// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "values.h"
#include "robot_host.h"
#include "robot_trace.h"
#include "action_delivery.h"
#include "../motion/avoidance/input.h"
#include <variant>

namespace rgn_java::jni::mission {
struct CustomRobot;
struct StandardRobot;

// One allocation per peer. O(1) dispatch on borrowed pointers keeps the
// retained journey proof out of every custom mission's resident storage.
// The base releases the host after the selected controller and adapted worlds.
class RobotOwner {
public:
    virtual ~RobotOwner() = default;
    RobotHost& host() noexcept {
        return *host_;
    }
    CustomRobot& custom() {
        return *std::get<CustomRobot*>(state());
    }
    StandardRobot& standard() {
        return *std::get<StandardRobot*>(state());
    }
    template <class Operation>
    decltype(auto) visit(Operation operation) {
        return std::visit([&](auto* owner) { return operation(owner->controller); }, state());
    }

protected:
    explicit RobotOwner(std::shared_ptr<RobotHost> host) : host_(std::move(host)) {}
    using State = std::variant<CustomRobot*, StandardRobot*>;

private:
    virtual State state() noexcept = 0;
    std::shared_ptr<RobotHost> host_;
};

struct CustomRobot final : RobotOwner {
    CustomRobot(std::shared_ptr<RobotHost> host, rgn::Robot robot)
        : RobotOwner(std::move(host)), controller(std::move(robot)) {}
    rgn::Robot controller;
    ActionDelivery<rgn::RobotActionPoll> actions;

private:
    State state() noexcept override {
        return this;
    }
};

struct StandardRobot final : RobotOwner {
    StandardRobot(std::shared_ptr<RobotHost>, JNIEnv&, rgn::RobotJourney, jobject, jlong);
    rgn::RobotJourney controller;
    const jlong body;
    bool started{};
    std::unique_ptr<JourneyRecording> recording;
    std::optional<CallbackDispatch> target;
    std::optional<GlobalReference> sampling;
    jmethodID submit{}, reconcile{};
    std::uint64_t work{};
    std::size_t scratch{};

private:
    State state() noexcept override {
        return this;
    }
};

enum class RobotApi {
    mission,
    journey
};
jobject openRobot(JNIEnv&,
                  rgn::DecisionStatus,
                  std::unique_ptr<RobotOwner> = {},
                  RobotApi = RobotApi::mission);
rgn::RobotLimits readLimits(JNIEnv&, Record&);
std::shared_ptr<RobotHost>
configureRobot(JNIEnv&, rgn::RobotBuilder&, jobject, jobject, jobject, jobject, Record&);

template <class Operation>
rgn::DecisionStatus withAvoidance(JNIEnv* env,
                                  jobject neighbors,
                                  jlong maximumBytes,
                                  rgn::WorkBudget& work,
                                  Operation operation) {
    using Status = rgn::DecisionStatus;
    try {
        const auto cap = size(maximumBytes);
        if (neighbors && cap < sizeof(rgn::AvoidancePhaseInput))
            return Status::memoryLimit;
        rgn::QuotaResource scratch(cap, *std::pmr::new_delete_resource());
        const avoidance::Input input(*env, neighbors, false, work, scratch);
        return operation(input.get());
    } catch (const avoidance::Refusal& refusal) {
        return refusal.status == avoidance::Kind::stale ? Status::waitingForObservation
                                                        : Status::invalidInput;
    } catch (const steering::Refusal& refusal) {
        return refusal.status == rgn::SteeringStatus::workLimit     ? Status::workLimit
               : refusal.status == rgn::SteeringStatus::memoryLimit ? Status::memoryLimit
                                                                    : Status::invalidInput;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return Status::memoryLimit;
    } catch (const std::bad_alloc&) {
        pending(*env);
        return Status::allocationFailure;
    }
}
}
