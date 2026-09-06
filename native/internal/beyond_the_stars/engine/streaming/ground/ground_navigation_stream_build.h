#pragma once

#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <memory>
#include <span>
#include <stop_token>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine::ground_streaming_detail {

enum class TileBuildStatus {
    ready,
    empty,
    failed,
};

struct TileBuild {
    TileBuildStatus status{TileBuildStatus::failed};
    std::shared_ptr<GroundNavigationProvider> provider;
    bool requiresRefinement{};
    // Retain the actual attempt's cause; diagnostics must not rebuild geometry or change budgets.
    GroundBuildStatus failureStatus{GroundBuildStatus::navigationMeshFailure};
    std::string failureMessage;
    std::exception_ptr failureException;
};

template <typename Function>
void parallelForTiles(std::size_t count, std::stop_token stopToken, Function&& function) {
    if (count == 0)
        return;
    const std::size_t hardwareWorkers =
        std::max<std::size_t>(1U, std::thread::hardware_concurrency());
    const std::size_t workerCount = std::min(count, hardwareWorkers);
    std::atomic_size_t cursor{};
    const auto consume = [&] {
        while (!stopToken.stop_requested()) {
            const std::size_t index = cursor.fetch_add(1U, std::memory_order_relaxed);
            if (index >= count)
                return;
            function(index);
        }
    };
    if (workerCount == 1U) {
        consume();
        return;
    }
    std::vector<std::jthread> workers;
    workers.reserve(workerCount);
    for (std::size_t worker = 0; worker < workerCount; ++worker)
        workers.emplace_back(consume);
}

[[nodiscard]] TileBuild buildTile(const TileInput& tile,
                                  const GroundBuildSettings& settings,
                                  const std::shared_ptr<RetainedMemoryBudget>& retainedBudget = {});

[[nodiscard]] std::vector<TileBuild>
buildTiles(std::span<const TileInput> tiles,
           const GroundBuildSettings& initialSettings,
           const GroundBuildSettings* fallbackSettings,
           const std::shared_ptr<RetainedMemoryBudget>& retainedBudget = {});

[[nodiscard]] std::string diagnoseTileBuildFailure(const TileInput& tile, const TileBuild& failure);

} // namespace beyond_the_stars::engine::ground_streaming_detail
