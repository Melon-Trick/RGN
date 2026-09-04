#include <beyond_the_stars/navigation/engine/managed_navigation_provider.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars::engine_detail {
namespace {

Aabb queryBounds(Vec3 start, Vec3 goal) noexcept {
    return {{std::min(start.x, goal.x), std::min(start.y, goal.y), std::min(start.z, goal.z)},
            {std::max(start.x, goal.x), std::max(start.y, goal.y), std::max(start.z, goal.z)}};
}

Aabb pathBounds(const Path& path, Vec3 start, Vec3 goal) noexcept {
    Aabb result = queryBounds(start, goal);
    for (const PathPoint& point : path.points) {
        result.min.x = std::min(result.min.x, point.position.x);
        result.min.y = std::min(result.min.y, point.position.y);
        result.min.z = std::min(result.min.z, point.position.z);
        result.max.x = std::max(result.max.x, point.position.x);
        result.max.y = std::max(result.max.y, point.position.y);
        result.max.z = std::max(result.max.z, point.position.z);
    }
    return result;
}

} // namespace

struct ManagedNavigationProvider::CacheKey {
    Vec3 start{};
    Vec3 goal{};
    QueryPathPolicy policy;

    bool operator==(const CacheKey&) const noexcept = default;
};

struct ManagedNavigationProvider::CacheEntry {
    CacheKey key;
    Aabb queryBounds{};
    PathResult result;
};

ManagedNavigationProvider::~ManagedNavigationProvider() = default;

ManagedNavigationProvider::ManagedNavigationProvider(
    std::shared_ptr<const INavigationProvider> provider,
    NavigationRegionPolicy policy,
    std::size_t defaultCacheCapacity)
    : provider_(std::move(provider)), policy_(policy),
      cacheCapacity_(policy.maximumCachedPaths == 0 ? defaultCacheCapacity
                                                    : policy.maximumCachedPaths) {}

NavDomain ManagedNavigationProvider::domain() const noexcept {
    return provider_ ? provider_->domain() : NavDomain{};
}

bool ManagedNavigationProvider::valid() const noexcept {
    return provider_ && provider_->valid() && policy_.valid();
}

Aabb ManagedNavigationProvider::bounds() const noexcept {
    return provider_ ? provider_->bounds() : Aabb{};
}

bool ManagedNavigationProvider::compatible(const QueryOptions& options) const noexcept {
    return options.traversal.agentRadius >= policy_.minimumAgentRadius
           && options.traversal.agentRadius <= policy_.maximumAgentRadius;
}

bool ManagedNavigationProvider::cacheable(const QueryOptions& options) const noexcept {
    return cacheCapacity_ > 0 && !options.execution.observer
           && !options.policies.heuristicCalculator && !options.policies.traversalCostCalculator
           && !options.policies.queryFilter;
}

ManagedNavigationProvider::CacheKey
ManagedNavigationProvider::key(Vec3 start, Vec3 goal, const QueryOptions& options) const noexcept {
    return {start, goal, options.pathPolicy()};
}

void ManagedNavigationProvider::applySelectionCost(PathResult& result) const noexcept {
    if (!result)
        return;
    result.path.cost *= policy_.traversalCostScale;
}

PathResult
ManagedNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!valid() || !compatible(options))
        return {PathStatus::noPath, {}, "agent is incompatible with this navigation LOD"};
    if (options.execution.cancellationRequested())
        return {PathStatus::cancelled, {}, "managed provider query cancelled"};
    if (std::chrono::steady_clock::now() >= options.execution.deadline)
        return {PathStatus::timedOut, {}, "managed provider query deadline exceeded"};
    if (!cacheable(options)) {
        PathResult result = provider_->findPath(start, goal, options);
        applySelectionCost(result);
        return result;
    }
    const CacheKey requested = key(start, goal, options);
    {
        std::scoped_lock lock(cacheMutex_);
        const auto found = std::find_if(cache_.begin(), cache_.end(), [&](const CacheEntry& entry) {
            return entry.key == requested;
        });
        if (found != cache_.end()) {
            CacheEntry promoted = std::move(*found);
            cache_.erase(found);
            cache_.push_front(std::move(promoted));
            hits_.fetch_add(1, std::memory_order_relaxed);
            return cache_.front().result;
        }
    }
    misses_.fetch_add(1, std::memory_order_relaxed);
    PathResult result = provider_->findPath(start, goal, options);
    applySelectionCost(result);
    if (!result)
        return result;
    {
        std::scoped_lock lock(cacheMutex_);
        cache_.push_front({requested, pathBounds(result.path, start, goal), result});
        if (cache_.size() > cacheCapacity_) {
            cache_.pop_back();
            evictions_.fetch_add(1, std::memory_order_relaxed);
        }
    }
    return result;
}

PathEstimate
ManagedNavigationProvider::estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    PathResult result = findPath(start, goal, options);
    const Vec3 endpoint = result.path.points.empty() ? start : result.path.points.back().position;
    std::optional<Path> path;
    if (result)
        path = std::move(result.path);
    return {result.status,
            path ? path->cost : std::numeric_limits<float>::infinity(),
            endpoint,
            std::move(path),
            std::move(result.message)};
}

void ManagedNavigationProvider::invalidate(Aabb changedBounds) const {
    if (!changedBounds.valid())
        return;
    std::scoped_lock lock(cacheMutex_);
    const auto previous = cache_.size();
    std::erase_if(cache_, [&](const CacheEntry& entry) {
        return entry.queryBounds.intersects(changedBounds);
    });
    invalidations_.fetch_add(previous - cache_.size(), std::memory_order_relaxed);
}

NavigationEngineCacheStats ManagedNavigationProvider::cacheStats() const noexcept {
    std::scoped_lock lock(cacheMutex_);
    return {cache_.size(),
            hits_.load(std::memory_order_relaxed),
            misses_.load(std::memory_order_relaxed),
            evictions_.load(std::memory_order_relaxed),
            invalidations_.load(std::memory_order_relaxed)};
}

const std::shared_ptr<const INavigationProvider>&
ManagedNavigationProvider::provider() const noexcept {
    return provider_;
}

const NavigationRegionPolicy& ManagedNavigationProvider::policy() const noexcept {
    return policy_;
}

} // namespace beyond_the_stars::engine_detail
