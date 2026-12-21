// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot_trace.h>
#include <stdexcept>

namespace rgn_tests {
struct ReplayCounts {
    std::size_t receipts{}, firstCommand{};
};

// Recreate grants and deliver recorded receipts to a fresh journey. The
// scenario restores observations and input events, never physical effects.
inline ReplayCounts verifyJourney(rgn::RobotReplay& replay,
                                  rgn::RobotJourney& journey,
                                  rgn::WorkContext& work,
                                  auto&& restore,
                                  bool refuse = false) {
    using namespace rgn;
    ReplayCounts counts;
    while (auto input = replay.next()) {
        if (auto tick = std::get_if<RobotTraceTick>(&*input)) {
            if (tick->availableWork > work.work.limit())
                throw std::runtime_error("host tick grant");
            restore(*tick);
            WorkBudget grant(refuse ? 0 : tick->availableWork);
            WorkContext limited{grant, work.memory};
            const auto result = journey.tick(tick->now, tick->observation, tick->step, limited);
            if (result.command && !counts.firstCommand)
                counts.firstCommand = replay.record();
            replay.verify(result, journey.problem());
        } else if (auto value = std::get_if<RobotTraceReceipt>(&*input)) {
            if (value->availableWork > work.work.limit())
                throw std::runtime_error("host receipt grant");
            ++counts.receipts;
            WorkBudget grant(value->availableWork);
            replay.verify(journey.receiveMovement(value->receipt, grant));
        } else
            replay.verify(journey);
    }
    return counts;
}
}
