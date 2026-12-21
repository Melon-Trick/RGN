// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

#include <rgn/movement/movement.h>
#include <cstddef>
#include <optional>
#include <span>

namespace rgn {
struct TrajectoryInterval {
    double begin;
    double end;
    std::optional<Aabb> bounds{};
};

struct TrajectoryBoundsReport {
    MovementStatus status;
    std::size_t completed;
};

// Only for independent, already requested intervals. If a box decides whether
// another query is needed, keep using trajectory.bounds(begin, end) directly.
// The caller owns the rows. Only rows [0, completed) were written this time.
// The failure row and the suffix retain their old contents, even on reuse.
[[nodiscard]] inline TrajectoryBoundsReport
queryTrajectoryBounds(MovementTrajectory& trajectory, std::span<TrajectoryInterval> rows) {
    // O(k) dispatch and O(1) extra space for k attempted queries, plus the
    // model's own work. Do not reorder or preflight later rows: the original
    // trajectory owns validation, budget debits and the first latched failure.
    std::size_t completed = 0;
    for (auto& row : rows) {
        const auto result = trajectory.bounds(row.begin, row.end);
        if (result.status != MovementStatus::ready)
            return {result.status, completed};
        if (!result.bounds)
            return {MovementStatus::invalidInput, completed};
        row.bounds = result.bounds;
        ++completed;
    }
    return {MovementStatus::ready, completed};
}
}
