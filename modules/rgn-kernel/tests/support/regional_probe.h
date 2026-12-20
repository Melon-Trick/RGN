// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "tracking_resource.h"
#include <rgn/navigation/execution.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string_view>
#include <vector>

namespace rgn_tests {
struct RegionalSample {
    std::uint64_t sequence, version;
    rgn::MovementCommandKind kind;
    rgn::SourceRevision execution, source, model;
    std::optional<rgn::SourceRevision> region, permit, owner;
    rgn::MovementState before, initial, terminal;
    double time, begin, end;
    bool release;
    friend bool operator==(const RegionalSample&, const RegionalSample&) = default;
};
using RegionalTrace = std::vector<RegionalSample>;
// Timing is wall-clock diagnostic data. A frontier deadline is on the
// simulated observation clock, never inferred from how fast the test runs.
struct RegionalProbe {
    using Clock = std::chrono::steady_clock;
    Clock::time_point started{Clock::now()};
    std::chrono::nanoseconds firstCommand{}, firstMotion{}, preparation{};
    double frontierTime{};
    std::size_t commands{}, interruptions{}, transfers{}, allocations{}, summaryAllocations{};
    std::size_t detailPeak{}, summaryPeak{}, joint{}, cachePeak{}, cacheAllocations{};
    std::uint64_t routeWork{}, streamWork{};
    RegionalTrace* trace{};

    void submit(const rgn::MovementCommand& command) {
        if (trace) {
            const auto& before = command.before();
            const auto& request = command.candidate().request();
            trace->push_back({command.sequence(),
                              before.version,
                              command.kind(),
                              command.execution(),
                              before.source,
                              command.candidate().modelRevision(),
                              command.regionalRevision(),
                              command.regionalContinuation(),
                              before.owner,
                              before.state,
                              request.initial,
                              request.terminal,
                              before.time,
                              command.begin(),
                              command.end(),
                              command.releasesAtPhaseEnd()});
        }
        if (++commands == 1)
            firstCommand = elapsed();
        if (command.kind() == rgn::MovementCommandKind::interrupt)
            ++interruptions;
    }
    void moved(rgn::Vec3 before, rgn::Vec3 after) {
        if (!firstMotion.count() && before != after)
            firstMotion = elapsed();
    }
    void resources(const TrackingResource& detail,
                   const TrackingResource& summary,
                   std::uint64_t work,
                   std::size_t residence) {
        allocations = detail.allocations;
        summaryAllocations = summary.allocations;
        detailPeak = detail.peak;
        summaryPeak = summary.peak;
        routeWork = work;
        joint = std::max(joint, residence);
    }
    std::chrono::nanoseconds elapsed() const {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - started);
    }
    void print(const char* domain, std::string_view scenario, double brakeTime) const {
        std::printf(
            "regional-probe %s %.*s command_ns=%lld motion_ns=%lld preparation_ns=%lld elapsed_ns=%lld "
            "frontier=%.3f reserve_by=%.3f commands=%zu interruptions=%zu transfers=%zu "
            "credits=%llu stream_credits=%llu allocations=%zu summary_allocations=%zu "
            "detail_peak=%zu summary_peak=%zu joint=%zu cache_peak=%zu cache_allocations=%zu\n",
            domain,
            static_cast<int>(scenario.size()),
            scenario.data(),
            static_cast<long long>(firstCommand.count()),
            static_cast<long long>(firstMotion.count()),
            static_cast<long long>(preparation.count()),
            static_cast<long long>(elapsed().count()),
            frontierTime,
            frontierTime - brakeTime,
            commands,
            interruptions,
            transfers,
            static_cast<unsigned long long>(routeWork),
            static_cast<unsigned long long>(streamWork),
            allocations,
            summaryAllocations,
            detailPeak,
            summaryPeak,
            joint,
            cachePeak,
            cacheAllocations);
    }
};
} // namespace rgn_tests
