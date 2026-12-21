// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "robot_replay.h"
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <memory>

namespace rgn_tests {
enum class Delivery {
    target,
    recorded,
    offline,
    captured
};

// Compare the same gesture, receipt and proof machinery under both dispatch
// styles. Offline verification restores observations without entering submit.
template <class Pilot>
std::size_t deliverJourney(rgn::RobotJourney& journey,
                           const std::shared_ptr<Pilot>& pilot,
                           Delivery delivery,
                           rgn::WorkContext& logic,
                           rgn::WorkContext& actuation,
                           rgn::RobotTraceScenario scene,
                           double step,
                           std::span<std::byte> storage,
                           std::size_t& length,
                           std::chrono::steady_clock::time_point start,
                           std::chrono::steady_clock::time_point& first,
                           std::chrono::steady_clock::time_point& motion) {
    using namespace rgn;
    auto& observation = pilot->observed;
    const auto check = [](bool ok, const char* text) {
        if (!ok)
            throw std::runtime_error(text);
    };
    if (delivery == Delivery::offline) {
        RobotReplay replay(storage.first(length), storage.size());
        const auto& input = replay.scenario();
        check(input.schema == scene.schema && input.profile == scene.profile
                  && input.world == scene.world && input.body.value == scene.body.value
                  && input.metresPerUnit == scene.metresPerUnit
                  && input.secondsPerTimeUnit == scene.secondsPerTimeUnit
                  && std::ranges::equal(input.configuration, scene.configuration)
                  && std::ranges::equal(input.geometry, scene.geometry),
              "replay setup");
        auto summary =
            rgn_tests::verifyJourney(replay, journey, logic, [&](const RobotTraceTick& tick) {
                check(tick.events.empty(), "unexpected terrain event");
                observation = tick.observation;
            });
        check(replay.status() == RobotTraceStatus::complete && pilot->effects.empty(),
              "replay without actuation");
        return summary.receipts;
    } else {
        std::optional<RobotTraceWriter> writer;
        if (delivery == Delivery::recorded || delivery == Delivery::captured)
            writer.emplace(storage, scene);
        for (int i = 0; i < 256 && !journey.finished(); ++i) {
            RobotTraceTick tick{
                MissionTime{i}, observation, step, logic.work.limit() - logic.work.used()};
            if (delivery == Delivery::recorded) {
                auto next = journey.tick(tick.now, observation, step, logic);
                writer->tick(tick, next, journey.problem());
                if (next.command) {
                    auto receipt = pilot->submit(*next.command, actuation);
                    auto available = logic.work.limit() - logic.work.used();
                    auto update = journey.receiveMovement(receipt, logic.work);
                    writer->receipt({receipt, available}, update);
                    check(update.status == DecisionStatus::ready, "confirmed command");
                }
            } else {
                auto next =
                    writer ? journey.tick(
                                 tick.now, observation, step, logic, *pilot, actuation, *writer)
                           : journey.tick(tick.now, observation, step, logic, *pilot, actuation);
                check(!next.command, "automatic owns dispatch");
            }
            if (first == start && !pilot->effects.empty())
                first = std::chrono::steady_clock::now();
            if (motion == start && observation.time > 0)
                motion = std::chrono::steady_clock::now();
        }
        if (writer) {
            check(writer->finish(journey) == RobotTraceStatus::complete, "record journey");
            length = writer->bytes().size();
        }
    }
    return pilot->effects.size();
}

inline void reportJourney(unsigned id,
                          Delivery delivery,
                          std::chrono::steady_clock::time_point start,
                          std::chrono::steady_clock::time_point first,
                          std::chrono::steady_clock::time_point motion,
                          std::chrono::steady_clock::time_point end,
                          const auto& memory,
                          const auto& plan,
                          std::size_t checks,
                          std::size_t effects,
                          std::size_t length) {
    auto us = [&](auto instant) {
        return std::chrono::duration<double, std::micro>(instant - start).count();
    };
    std::printf("sample %u %u %.3f %.3f %.3f %zu %zu %llu %zu %zu %zu %zu\n",
                id,
                unsigned(delivery),
                us(first),
                us(motion),
                us(end),
                memory.allocations,
                memory.peak,
                static_cast<unsigned long long>(plan.planningWork),
                plan.sourceResidentBytes,
                checks,
                effects,
                delivery == Delivery::target ? 0 : length);
}
}
