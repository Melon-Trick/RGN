// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "schedule_world.h"
#include <rgn/navigation/coordination_replay.h>
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn_java::jni::navigation::coordination {
struct Route {
    explicit Route(std::pmr::memory_resource& storage)
        : states(&storage), legModels(&storage), holdModels(&storage) {}

    rgn::MovementBody body{};
    std::pmr::vector<rgn::MovementState> states;
    std::pmr::vector<rgn::SourceRevision> legModels, holdModels;
};

struct ReplayState {
    ReplayState(std::pmr::memory_resource&,
                const rgn::CoordinationSchedule&,
                const rgn::SearchReport&,
                std::span<const rgn::SearchPathStep>,
                std::span<const Route>);

    std::pmr::vector<rgn::CoordinationReplayRoute> routes;
    std::pmr::vector<rgn::CoordinationReplayMember> members;
    rgn::CoordinationReplay cursor;
};

struct SchedulePeer {
    SchedulePeer(JNIEnv&,
                 jobject world,
                 std::size_t callback,
                 std::size_t bytes,
                 std::size_t steps,
                 std::uint64_t maximumWork);
    rgn::SearchReport report() const noexcept;
    rgn::SearchReport advance(std::uint64_t maximum);
    rgn::SearchSourceStatus select();

    rgn::WorkBudget work;
    rgn::QuotaResource storage;
    ScheduleWorld world;
    std::pmr::vector<Route> routes;
    std::pmr::vector<std::uint64_t> legs;
    std::pmr::vector<rgn::CoordinationSubgroup> subgroups;
    std::pmr::vector<std::uint64_t> progress;
    std::pmr::vector<rgn::SearchPathStep> path;
    const std::size_t maximumPathSteps;
    bool callbackFailed{};
    rgn::SearchReport selected;
    std::optional<rgn::CoordinationSchedule> schedule;
    std::unique_ptr<rgn::SearchQuery> query;
    // Destruction precedes the borrowed schedule, path and captured routes.
    std::optional<ReplayState> replay;
};

SchedulePeer& schedulePeer(jlong handle);
}
