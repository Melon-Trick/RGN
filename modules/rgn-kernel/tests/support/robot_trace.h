// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot_trace.h>
#include <rgn/movement/movement_builder.h>
#include "simulation/force_host.h"
#include <vector>

namespace rgn_tests {
// Explicit schema for the SDK's supported three-state flight. Each fixture
// type owns its world decoder. The kernel does not interpret opaque models.
enum class FlightFault {
    lost,
    stale,
    refused,
    takeover
};
struct FlightEffect {
    rgn::MovementCommandKind kind;
    rgn::SourceRevision execution, world;
    std::uint64_t sequence, version;
    rgn::ExecutionReceiptStatus disposition;
    rgn::ExecutionIssue issue;
    rgn::MovementStatus movement;
    rgn::MovementState state;
    double time;
    std::optional<rgn::SourceRevision> owner;
    friend bool operator==(const FlightEffect&, const FlightEffect&) = default;
};
struct RobotTraceTrial {
    static constexpr rgn::SourceRevision schema{1, 1};
    static constexpr rgn::MovementLimits limits{20, 100, 100, 10};
    static constexpr rgn::MovementObjective objective{2, 1, 3};
    static constexpr std::byte available{1}, manual{2};
    std::span<std::byte> storage;
    rgn::RobotReplay* replay{};
    double origin{}, duration{1}, floor{-100};
    bool changeCommand{}, refuse{}, loseReceipt{};
    std::optional<double> simulationStep;
    std::uint64_t effects{}, physicsSteps{};
    std::size_t written{}, acknowledged{}, firstCommandRecord{};
    rgn::RobotTraceStatus status{rgn::RobotTraceStatus::ready};
    std::optional<rgn::RobotTraceWriter> writer;
    std::optional<FlightFault> fault;
    bool automatic{}, omitTakeover{};
    std::vector<FlightEffect> settled;
    void exercise(rgn::RobotJourney&,
                  rgn::studio::simulation::ForceHost&,
                  rgn::SourceRevision&,
                  bool& waiting,
                  rgn::WorkContext&,
                  double step,
                  unsigned maximumPolls);
    void prepare(const rgn::NavigationConfiguration&,
                 const rgn::studio::simulation::ForceBodySettings&);
    void decode();
    void verify(rgn::RobotJourney&,
                rgn::WorkContext&,
                bool& waiting,
                std::optional<rgn::MovementObservation>&);
};
void robotTraceContracts(int argc, char** argv, void (*run)(RobotTraceTrial&));
}
