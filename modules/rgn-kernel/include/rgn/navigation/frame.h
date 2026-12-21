// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace rgn {
// Cooperative scheduling only. The caller still owns simulation time, the
// cumulative WorkBudget and any upstream allocation ceiling. A callback, one
// solver step or final path validation cannot be preempted once entered.
struct NavigationFrameLimits {
    std::uint64_t maximumSteps;
    std::chrono::nanoseconds maximumElapsed;
};

enum class NavigationFrameStop {
    unsupported,
    invalidLimits,
    stepLimit,
    timeLimit,
    settled
};

struct NavigationStageUsage {
    std::uint64_t credits{};
    std::chrono::nanoseconds elapsed{};
};

struct NavigationFrameMemory {
    std::size_t limit, resident, peak;
};

// The plan/session report remains authoritative for success, failure and
// coverage. A settled owner may have no path. Slice limits never imply that.
struct NavigationFrameReport {
    NavigationFrameStop stop{NavigationFrameStop::unsupported};
    NavigationFrameLimits limits{};
    // Number of single-step calls, including a possible final queue check.
    std::uint64_t steps{};
    std::chrono::nanoseconds elapsed{};
    NavigationStageUsage preparation{}, repair{}, validation{};
    std::uint64_t workLimit{}, workUsed{};
    // Only present for a directly supplied QuotaResource. Its counters cover
    // all users of that resource. Stage peaks remain on the navigation report.
    std::optional<NavigationFrameMemory> memory{};
    bool validationPending{};

    [[nodiscard]] bool overran() const noexcept {
        return limits.maximumElapsed.count() >= 0 && elapsed > limits.maximumElapsed;
    }
};
}
