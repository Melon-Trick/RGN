// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>
#include <limits>

namespace rgn::navigation_detail {
struct CaptureFailure {
    ConfigurationStatus status;
};
inline void requireCapture(bool value, ConfigurationStatus status) {
    if (!value)
        throw CaptureFailure{status};
}
struct CaptureWork {
    NavigationCaptureLimits limits;
    WorkBudget& budget;
    NavigationCaptureStatistics statistics;
    void charge(std::size_t count = 1) {
        static_assert(std::numeric_limits<std::size_t>::digits <= 64);
        requireCapture(budget.consume(count), ConfigurationStatus::workLimit);
    }
    void take(std::size_t count,
              std::size_t maximum,
              std::size_t& used,
              ConfigurationStatus issue = ConfigurationStatus::collectionLimit) {
        requireCapture(count <= maximum - used, issue);
        charge(count);
        used += count;
    }
    void key(std::pmr::string& output, std::string_view input) {
        charge();
        take(input.size(),
             limits.maximumKeyBytes,
             statistics.keyBytes,
             ConfigurationStatus::keyLimit);
        output.assign(input);
    }
};
struct CapturedMovements {
    explicit CapturedMovements(std::pmr::memory_resource& memory)
        : keys(&memory), selection(&memory), overrides(&memory), durations(&memory) {}
    std::pmr::vector<std::pmr::string> keys;
    std::pmr::vector<std::string_view> selection;
    std::pmr::vector<MovementOverride> overrides;
    std::pmr::vector<std::pmr::vector<double>> durations;
    void capture(std::span<const std::string_view> selected,
                 std::span<const MovementOverride> patches,
                 CaptureWork& work) {
        work.take(selected.size(), work.limits.maximumMovementItems, work.statistics.movementItems);
        work.take(patches.size(), work.limits.maximumMovementItems, work.statistics.movementItems);
        // Both additions were checked against one remaining quota; the sum fits.
        // Reserve before publishing views, including SSO keys, so no later vector
        // relocation invalidates them. O(M+K+D) capture, no key lookup or model call.
        keys.reserve(selected.size() + patches.size());
        selection.reserve(selected.size());
        overrides.reserve(patches.size());
        durations.reserve(patches.size());
        for (auto key : selected) {
            keys.emplace_back();
            work.key(keys.back(), key);
            selection.emplace_back(keys.back());
        }
        for (const auto& patch : patches) {
            keys.emplace_back();
            work.key(keys.back(), patch.key);
            durations.emplace_back();
            overrides.push_back({keys.back(), patch.definition, patch.objective, {}});
            if (patch.generation) {
                const auto input = patch.generation->durations;
                work.take(input.size(), work.limits.maximumDurations, work.statistics.durations);
                durations.back().assign(input.begin(), input.end());
                overrides.back().generation = *patch.generation;
                overrides.back().generation->durations = durations.back();
            }
        }
    }
};
}
