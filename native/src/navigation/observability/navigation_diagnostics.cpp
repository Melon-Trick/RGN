#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace beyond_the_stars {

NavigationQueryDebugTrace::NavigationQueryDebugTrace(std::size_t maximumRecordedNodes)
    : maximumRecordedNodes_(maximumRecordedNodes) {
    nodes_.reserve(std::min<std::size_t>(maximumRecordedNodes, 65'536));
}

void NavigationQueryDebugTrace::expanded(VolumeId volume,
                                         Int3 coordinate,
                                         float accumulatedCost) noexcept {
    try {
        std::lock_guard lock(mutex_);
        if (nodes_.size() < maximumRecordedNodes_)
            nodes_.push_back({volume, coordinate, accumulatedCost});
        else
            ++droppedNodeCount_;
    } catch (...) {
        std::lock_guard lock(mutex_);
        ++droppedNodeCount_;
    }
}

std::vector<NavigationExpandedNode> NavigationQueryDebugTrace::nodes() const {
    std::lock_guard lock(mutex_);
    return nodes_;
}

std::size_t NavigationQueryDebugTrace::droppedNodeCount() const noexcept {
    std::lock_guard lock(mutex_);
    return droppedNodeCount_;
}

void NavigationQueryDebugTrace::clear() noexcept {
    std::lock_guard lock(mutex_);
    nodes_.clear();
    droppedNodeCount_ = 0;
}

NavigationDebugFrame
NavigationDebugFrameBuilder::capture(const Volume& volume,
                                     const Path* path,
                                     std::span<const NavigationExpandedNode> expandedNodes,
                                     std::size_t maximumPrimitives) {
    NavigationDebugFrame result;
    result.volumeRevision = volume.revision();
    if (maximumPrimitives == 0) {
        result.truncated = true;
        return result;
    }
    result.primitives.reserve(std::min<std::size_t>(maximumPrimitives, 65'536));
    const auto append = [&](NavigationDebugPrimitive primitive) {
        if (result.primitives.size() >= maximumPrimitives) {
            result.truncated = true;
            return false;
        }
        result.primitives.push_back(primitive);
        return true;
    };
    for (const Int3 coordinate : volume.occupiedVoxels()) {
        const Aabb bounds = volume.voxelBounds(coordinate);
        if (!append({NavigationDebugPrimitiveKind::occupiedVoxel, bounds.min, bounds.max, 1.0F}))
            return result;
    }
    if (path) {
        for (std::size_t index = 1; index < path->points.size(); ++index)
            if (!append({NavigationDebugPrimitiveKind::pathSegment,
                         path->points[index - 1].position,
                         path->points[index].position,
                         path->points[index].recommendedSpeed}))
                return result;
        for (const auto& sample : path->corridor)
            if (!append({NavigationDebugPrimitiveKind::corridorSample,
                         sample.center,
                         sample.center,
                         sample.availableRadius}))
                return result;
    }
    for (const auto& node : expandedNodes) {
        if (node.volume != volume.id())
            continue;
        const Vec3 center = volume.voxelCenter(node.coordinate);
        if (!append(
                {NavigationDebugPrimitiveKind::expandedNode, center, center, node.accumulatedCost}))
            return result;
    }
    return result;
}

NavigationDiagnostics::NavigationDiagnostics(std::size_t maximumRecords,
                                             std::shared_ptr<INavigationLogger> logger)
    : maximumRecords_(maximumRecords),
      logger_(logger ? std::move(logger) : std::make_shared<NavigationNullLogger>()) {
    records_.reserve(std::min<std::size_t>(maximumRecords, 4'096));
}

void NavigationDiagnostics::log(NavigationLogLevel level,
                                std::string_view category,
                                std::string_view message) noexcept {
    try {
        NavigationLogRecord record{
            level, std::chrono::steady_clock::now(), std::string(category), std::string(message)};
        logger_->write(record);
        if (maximumRecords_ == 0)
            return;
        std::lock_guard lock(mutex_);
        if (records_.size() == maximumRecords_)
            records_.erase(records_.begin());
        records_.push_back(std::move(record));
    } catch (...) {
        static_cast<void>(0);
    }
}

std::vector<NavigationLogRecord> NavigationDiagnostics::records() const {
    std::lock_guard lock(mutex_);
    return records_;
}

void NavigationDiagnostics::clear() noexcept {
    std::lock_guard lock(mutex_);
    records_.clear();
}

} // namespace beyond_the_stars
