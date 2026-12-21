// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/action_storage.h"
#include "detail/machine_storage.h"
#include "detail/robot_storage.h"
#include "detail/setup.h"
#include <set>

namespace rgn {
using namespace mission_detail;
namespace {
bool checkPlan(RobotStorage& robot,
               const ActionPlanStorage& plan,
               MissionResourceId resource,
               WorkBudget& work) noexcept {
    for (const auto& node : plan.nodes) {
        if (!work.consume(1))
            return false;
        if (node.operation != ActionPlanStorage::Operation::invoke)
            continue;
        if (!work.consume(std::bit_width(robot.actions.size()) + 1))
            return false;
        auto action =
            std::ranges::lower_bound(robot.actions, node.action, {}, &RobotRegistration::id);
        if (action == robot.actions.end() || action->id != node.action)
            continue;
        // The same action ID can have a different schema in another plan.
        // Check every used schema before remembering the registration.
        const auto& schema = plan.actions[node.schema];
        const auto claims = claimRange(plan, schema);
        if (!work.consume(std::bit_width(claims.size()) + 1)
            || schema.output != MissionValueKind::unit
            || !std::ranges::binary_search(claims, resource, {}, &ActionClaim::id))
            return false;
        action->declared = true;
    }
    return true;
}

DecisionStatus validateActions(RobotStorage& robot,
                               const MachineStorage& root,
                               MissionResourceId resource,
                               WorkBudget& work) {
    if (robot.actions.empty())
        return DecisionStatus::ready;
    auto invalid = [&] {
        return work.exhausted() ? DecisionStatus::workLimit : DecisionStatus::invalidInput;
    };
    // Visit each immutable definition and shared plan once. For E mount
    // links and D definitions, the seen set costs O(E log D) work and
    // O(D) scratch under the robot byte cap. Each plan visits its own nodes.
    std::pmr::set<const MachineStorage*> seen(robot.memory);
    std::pmr::set<const ActionPlanStorage*> plans(robot.memory);
    std::pmr::vector<const MachineStorage*> frontier(robot.memory);
    seen.insert(&root);
    frontier.push_back(&root);
    while (!frontier.empty()) {
        const auto* definition = frontier.back();
        frontier.pop_back();
        for (const auto& mount : definition->mounts) {
            if (!work.consume(2 * std::bit_width(seen.size()) + 1))
                return DecisionStatus::workLimit;
            if (seen.insert(mount.definition.get()).second)
                frontier.push_back(mount.definition.get());
        }
        for (const auto& bound : definition->actions) {
            if (!work.consume(2 * std::bit_width(plans.size()) + 1))
                return DecisionStatus::workLimit;
            if (!plans.insert(bound.plan.get()).second)
                continue;
            if (!checkPlan(robot, *bound.plan, resource, work))
                return invalid();
        }
    }
    return std::ranges::all_of(robot.actions, &RobotRegistration::declared)
               ? DecisionStatus::ready
               : DecisionStatus::invalidInput;
}
}

bool mission_detail::navigationAction(const RobotStorage& robot, MissionActionId action) noexcept {
    return std::ranges::binary_search(robot.actions, action, {}, &RobotRegistration::id);
}

RobotBuilder::RobotBuilder(std::uint64_t owner, MovementBody body) noexcept
    : owner_(owner), body_(body) {}

RobotBuilder& RobotBuilder::mission(const StateMachine& mission) noexcept {
    mission_ = mission;
    return *this;
}

RobotBuilder& RobotBuilder::usingProfile(const NavigationProfile& profile) noexcept {
    profile_ = profile;
    return *this;
}

RobotBuilder& RobotBuilder::in(const NavigationContext& context) noexcept {
    context_ = context;
    return *this;
}
RobotBuilder& RobotBuilder::regional(std::shared_ptr<const SearchRegistry> registry) noexcept {
    regional_ = std::move(registry);
    return *this;
}

RobotBuilder& RobotBuilder::host(std::shared_ptr<RobotHost> host) noexcept {
    host_ = std::move(host);
    return *this;
}

RobotBuilder& RobotBuilder::navigationActions(std::span<const MissionActionId> actions,
                                              MissionResourceId resource) noexcept {
    navigationActions_ = actions;
    movementResource_ = resource;
    return *this;
}

RobotOpen
RobotBuilder::open(RobotLimits limits, WorkContext& context, MissionTime start) const noexcept {
    if (!mission_ || !mission_->data_ || !host_
        || (limits.maximumPlanningTimePerPoll && limits.maximumPlanningTimePerPoll->count() <= 0)
        || (!navigationActions_.empty()
            && (!profile_ || bool(context_) == bool(regional_) || !limits.planningStepsPerPoll)))
        return {DecisionStatus::invalidInput, {}};
    if (navigationActions_.size() > limits.maximumNavigationActions)
        return {DecisionStatus::nodeLimit, {}};
    if (!context.work.consume(1) || !context.work.consume(navigationActions_.size())
        || !chargeSort(navigationActions_.size(), context.work))
        return {DecisionStatus::workLimit, {}};
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<RobotStorage> robot;
    const auto allocated = allocateSetup(limits.maximumBytes, context.memory, memory, robot);
    if (allocated != DecisionStatus::ready)
        return {allocated, {}};
    try {
        robot->memory = memory.get();
        robot->body = body_;
        robot->limits = limits;
        robot->context = context_;
        robot->regional = regional_;
        robot->profile = profile_;
        robot->host = host_;
        robot->actions.reserve(navigationActions_.size());
        for (const auto action : navigationActions_)
            robot->actions.push_back({action});
        std::ranges::sort(robot->actions, {}, &RobotRegistration::id);
        if (std::ranges::adjacent_find(robot->actions, {}, &RobotRegistration::id)
            != robot->actions.end())
            return {DecisionStatus::invalidInput, {}};
        const auto schema =
            validateActions(*robot, *mission_->data_, movementResource_, context.work);
        if (schema != DecisionStatus::ready)
            return {schema, {}};
        WorkContext missionContext{context.work, *memory};
        auto opened = mission_->open(limits.mission, missionContext, start, owner_);
        if (opened.status != DecisionStatus::ready)
            return {opened.status, {}};
        robot->mission.emplace(std::move(*opened.instance));
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {allocationStatus(memory.get()), {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
    return {DecisionStatus::ready, Robot(std::move(robot))};
}
}
