// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot_trace.h>
#include <rgn/movement/movement_builder.h>
#include "simulation/force_host.h"

namespace rgn_tests {
// Explicit schema for the SDK's supported three-state flight. Each fixture
// type owns its world decoder. The kernel does not interpret opaque models.
struct RobotTraceTrial {
    static constexpr rgn::SourceRevision schema{1, 1};
    static constexpr rgn::MovementLimits limits{20, 100, 100, 10};
    static constexpr rgn::MovementObjective objective{2, 1, 3};
    static constexpr std::byte available{1};
    std::span<std::byte> storage;
    rgn::RobotReplay* replay{};
    double origin{}, duration{1}, floor{-100};
    bool changeCommand{}, refuse{}, loseReceipt{};
    std::optional<double> simulationStep;
    std::uint64_t effects{}, physicsSteps{};
    std::size_t written{}, acknowledged{}, firstCommandRecord{};
    rgn::RobotTraceStatus status{rgn::RobotTraceStatus::ready};
    std::optional<rgn::RobotTraceWriter> writer;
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
