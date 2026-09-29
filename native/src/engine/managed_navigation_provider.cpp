#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <utility>

namespace beyond_the_stars::engine_detail {
namespace {

class ReclaimingBudget final : public RetainedMemoryBudget {
public:
    using RetainedMemoryBudget::RetainedMemoryBudget;
    std::weak_ptr<NavigationRetentionState> owner;

protected:
    bool reclaim(std::size_t bytes) const override {
        const auto state = owner.lock();
        return state && state->reclaim(bytes);
    }
};

std::size_t
entryBytes(const PathResult& result, std::size_t fixedBytes, bool includeShared = true) noexcept {
    const auto maximum = std::numeric_limits<std::size_t>::max();
    const auto dynamicBytes =
        includeShared ? pathDynamicStorageBytes(result.path) : pathOwnedStorageBytes(result.path);
    if (dynamicBytes > maximum - fixedBytes)
        return maximum;
    const auto bytes = dynamicBytes + fixedBytes;
    // Counting the string's capacity even for SSO is a conservative upper bound.
    if (result.message.capacity() >= maximum - bytes)
        return maximum;
    return bytes + result.message.capacity() + 1;
}

} // namespace

std::shared_ptr<NavigationRetentionState>
makeNavigationRetentionState(std::size_t maximumCacheBytes, std::size_t maximumRetainedBytes) {
    auto budget = std::make_shared<ReclaimingBudget>(maximumRetainedBytes);
    auto state = std::make_shared<NavigationRetentionState>(maximumCacheBytes, budget);
    budget->owner = state;
    return state;
}

bool NavigationRetentionState::reclaim(std::size_t bytes) {
    if (bytes > retainedBudget->maximum())
        return false;
    std::unique_lock lock(mutex);
    const auto availableCeiling = retainedBudget->maximum() - bytes;
    auto remaining = retainedEntries;
    while (retainedBudget->used() > availableCeiling && !recentProviders.empty() && remaining) {
        --remaining;
        recentProviders.back()->evictOldest(lock);
    }
    return retainedBudget->used() <= availableCeiling;
}

std::optional<RetainedMemoryBudget::Reservation>
NavigationRetentionState::reserve(std::size_t bytes) {
    std::unique_lock lock(mutex);
    auto reservation = retainedBudget->tryReserve(bytes);
    auto remaining = retainedEntries;
    while (!reservation && !recentProviders.empty() && remaining) {
        --remaining;
        recentProviders.back()->evictOldest(lock);
        reservation = retainedBudget->tryReserve(bytes);
    }
    return reservation;
}

bool NavigationRetentionState::resize(RetainedMemoryBudget::Reservation& reservation,
                                      std::size_t bytes) {
    std::unique_lock lock(mutex);
    auto remaining = retainedEntries;
    while (!reservation.resize(bytes)) {
        if (recentProviders.empty() || !remaining)
            return false;
        --remaining;
        recentProviders.back()->evictOldest(lock);
    }
    return true;
}

ManagedNavigationProvider::~ManagedNavigationProvider() {
    std::unique_lock lock(budget_->mutex);
    retiring_ = true;
    clearCache(lock);
}

ManagedNavigationProvider::ManagedNavigationProvider(
    std::shared_ptr<const INavigationProvider> provider,
    NavigationRegionPolicy policy,
    std::size_t defaultCacheCapacity,
    std::size_t maximumCacheBytes)
    : ManagedNavigationProvider(std::move(provider),
                                policy,
                                defaultCacheCapacity,
                                std::make_shared<NavigationRetentionState>(maximumCacheBytes)) {}

ManagedNavigationProvider::ManagedNavigationProvider(
    std::shared_ptr<const INavigationProvider> provider,
    NavigationRegionPolicy policy,
    std::size_t defaultCacheCapacity,
    std::shared_ptr<NavigationRetentionState> budget)
    : provider_(std::move(provider)), policy_(policy),
      cacheCapacity_(policy.maximumCachedPaths == 0 ? defaultCacheCapacity
                                                    : policy.maximumCachedPaths),
      budget_(budget ? std::move(budget) : std::make_shared<NavigationRetentionState>(0)) {}

void ManagedNavigationProvider::touchCache() const noexcept {
    budget_->recentProviders.splice(
        budget_->recentProviders.begin(), budget_->recentProviders, budgetPosition_);
}

void ManagedNavigationProvider::evictOldest(std::unique_lock<std::mutex>& lock) const noexcept {
    std::list<CacheEntry> retired;
    --budget_->retainedEntries;
    budget_->retainedBytes -= cache_.back().bytes;
    retainedBytes_ -= cache_.back().bytes;
    retired.splice(retired.begin(), cache_, std::prev(cache_.end()));
    evictions_.fetch_add(1, std::memory_order_relaxed);
    if (cache_.empty())
        budget_->recentProviders.erase(budgetPosition_);
    lock.unlock();
    retired.clear();
    lock.lock();
}

void ManagedNavigationProvider::clearCache(std::unique_lock<std::mutex>& lock) const noexcept {
    if (cache_.empty())
        return;
    budget_->retainedBytes -= retainedBytes_;
    budget_->retainedEntries -= cache_.size();
    budget_->recentProviders.erase(budgetPosition_);
    std::list<CacheEntry> retired;
    retired.splice(retired.begin(), cache_);
    retainedBytes_ = 0;
    lock.unlock();
    retired.clear();
    lock.lock();
}

NavDomain ManagedNavigationProvider::domain() const noexcept {
    return provider_ ? provider_->domain() : NavDomain{};
}

std::uint64_t ManagedNavigationProvider::revision() const noexcept {
    return provider_ ? provider_->revision() : 0;
}

std::optional<std::uint64_t> ManagedNavigationProvider::queryRevision() const noexcept {
    return provider_ ? provider_->queryRevision() : std::nullopt;
}

void ManagedNavigationProvider::observeRevision(std::uint64_t revision,
                                                std::unique_lock<std::mutex>& lock) const noexcept {
    if (revision <= observedRevision_)
        return;
    observedRevision_ = revision;
    ++epoch_;
    const auto previous = cache_.size();
    invalidations_.fetch_add(previous, std::memory_order_relaxed);
    clearCache(lock);
}

bool ManagedNavigationProvider::valid() const noexcept {
    return provider_ && provider_->valid() && policy_.valid();
}

Aabb ManagedNavigationProvider::bounds() const noexcept {
    return provider_ ? provider_->bounds() : Aabb{};
}

std::shared_ptr<const TrajectoryConstraint>
ManagedNavigationProvider::captureMotionConstraint(const Path& path) const {
    return provider_ ? provider_->captureMotionConstraint(path) : nullptr;
}

bool ManagedNavigationProvider::compatible(const QueryOptions& options) const noexcept {
    return options.traversal.agentRadius >= policy_.minimumAgentRadius
           && options.traversal.agentRadius <= policy_.maximumAgentRadius;
}

bool ManagedNavigationProvider::cacheable(const QueryOptions& options) const noexcept {
    return cacheCapacity_ > 0 && budget_->maximumBytes > 0 && !options.execution.observer
           && !options.policies.heuristicCalculator && !options.policies.traversalCostCalculator
           && !options.policies.queryFilter && !options.policies.generic;
}

ManagedNavigationProvider::CacheKey ManagedNavigationProvider::key(
    Vec3 start, Vec3 goal, const QueryOptions& options, std::uint64_t revision) const noexcept {
    return {start, goal, options.pathPolicy(), revision};
}

PathResult ManagedNavigationProvider::finalizePath(PathResult result,
                                                   float scale,
                                                   const RetainedMemoryBudget& budget) {
    if (!result)
        return result;
    result.path.cost *= scale;
    if (!retainPathCorridors(result.path, budget))
        return {PathStatus::budgetExceeded, {}, "corridor retained-payload budget exceeded"};
    return result;
}

PathResult
ManagedNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!start.finite() || !goal.finite() || !options.valid())
        return {PathStatus::invalidRequest, {}, "invalid managed provider query"};
    if (!valid() || !compatible(options))
        return {PathStatus::noPath, {}, "agent is incompatible with this navigation LOD"};
    if (options.execution.cancellationRequested())
        return {PathStatus::cancelled, {}, "managed provider query cancelled"};
    if (std::chrono::steady_clock::now() >= options.execution.deadline)
        return {PathStatus::timedOut, {}, "managed provider query deadline exceeded"};
    if (!cacheable(options)) {
        return finalizePath(provider_->findPath(start, goal, options),
                            policy_.traversalCostScale,
                            *budget_->retainedBudget);
    }
    const auto requestedRevision = queryRevision();
    if (!requestedRevision)
        return {PathStatus::invalidRequest, {}, "provider revision is unavailable"};
    const CacheKey requested = key(start, goal, options, *requestedRevision);
    std::uint64_t queryEpoch{};
    {
        std::unique_lock lock(budget_->mutex);
        if (retiring_)
            return {PathStatus::cancelled, {}, {}};
        observeRevision(requested.revision, lock);
        queryEpoch = epoch_;
        const auto found = std::find_if(cache_.begin(), cache_.end(), [&](const CacheEntry& entry) {
            return entry.key == requested;
        });
        if (found != cache_.end()) {
            cache_.splice(cache_.begin(), cache_, found);
            touchCache();
            hits_.fetch_add(1, std::memory_order_relaxed);
            return cache_.front().result;
        }
    }
    misses_.fetch_add(1, std::memory_order_relaxed);
    auto result = finalizePath(provider_->findPath(start, goal, options),
                               policy_.traversalCostScale,
                               *budget_->retainedBudget);
    if (!result)
        return result;
    // Preflight before copying a potentially very large provider result into the cache.
    constexpr auto fixedBytes = sizeof(CacheEntry) + 2 * sizeof(void*);
    if (entryBytes(result, fixedBytes) > budget_->maximumBytes
        || entryBytes(result, fixedBytes, false) > budget_->retainedBudget->maximum())
        return result;
    try {
        // Never hold the retention lock while entering a provider's publication lock. A build
        // may reclaim cached payload while publishing. The revision is also part of every key:
        // publication after this sample cannot make an old entry match a newer query.
        const auto completedRevision = queryRevision();
        if (!completedRevision)
            return {PathStatus::invalidRequest, {}, "provider revision is unavailable"};
        std::unique_lock lock(budget_->mutex);
        if (retiring_)
            return result;
        observeRevision(*completedRevision, lock);
        if (queryEpoch != epoch_ || requested.revision != completedRevision
            || requested.revision != observedRevision_)
            return result;
        const auto superseded = [&] {
            return retiring_ || queryEpoch != epoch_ || requested.revision != observedRevision_
                   || std::any_of(cache_.begin(), cache_.end(), [&](const CacheEntry& entry) {
                          return entry.key == requested;
                      });
        };
        // Concurrent/reentrant misses for the same key share one retained entry; first wins.
        if (superseded())
            return result;
        CacheEntry candidate{{}, requested, result, 0};
        candidate.bytes = entryBytes(candidate.result, fixedBytes);
        if (candidate.bytes > budget_->maximumBytes)
            return result;
        const auto ownedBytes = entryBytes(candidate.result, fixedBytes, false);
        std::optional<RetainedMemoryBudget::Reservation> reservation;
        // Reentrant callbacks may refill caches. Retire at most the initially observed
        // entry count; optional admission must not become an unbounded eviction loop.
        auto remaining = budget_->retainedEntries;
        for (;;) {
            if (superseded())
                return result;
            if (cache_.size() >= cacheCapacity_) {
                if (!remaining)
                    return result;
                --remaining;
                evictOldest(lock);
                continue;
            }
            if (budget_->retainedBytes > budget_->maximumBytes - candidate.bytes) {
                if (!remaining)
                    return result;
                --remaining;
                budget_->recentProviders.back()->evictOldest(lock);
                continue;
            }
            reservation = budget_->retainedBudget->tryReserve(ownedBytes);
            if (reservation)
                break;
            if (budget_->recentProviders.empty() || !remaining)
                return result; // Caller-owned payload is pinned; caching remains optional.
            --remaining;
            budget_->recentProviders.back()->evictOldest(lock);
        }
        candidate.reservation = std::move(*reservation);
        const bool wasEmpty = cache_.empty();
        cache_.push_front(std::move(candidate));
        if (wasEmpty) {
            try {
                budget_->recentProviders.push_front(this);
            } catch (...) {
                cache_.pop_front();
                throw;
            }
            budgetPosition_ = budget_->recentProviders.begin();
        } else {
            touchCache();
        }
        retainedBytes_ += cache_.front().bytes;
        budget_->retainedBytes += cache_.front().bytes;
        ++budget_->retainedEntries;
    } catch (const std::bad_alloc&) {
        // Cache admission is optional: a valid provider result still reaches the caller.
        return result;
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
    if (!changedBounds.valid() || !bounds().intersects(changedBounds))
        return;
    std::unique_lock lock(budget_->mutex);
    const auto previous = cache_.size();
    ++epoch_;
    invalidations_.fetch_add(previous, std::memory_order_relaxed);
    clearCache(lock);
}

NavigationEngineCacheStats ManagedNavigationProvider::cacheStats() const noexcept {
    std::unique_lock lock(budget_->mutex);
    return {cache_.size(),
            hits_.load(std::memory_order_relaxed),
            misses_.load(std::memory_order_relaxed),
            evictions_.load(std::memory_order_relaxed),
            invalidations_.load(std::memory_order_relaxed),
            retainedBytes_};
}

const std::shared_ptr<const INavigationProvider>&
ManagedNavigationProvider::provider() const noexcept {
    return provider_;
}

const NavigationRegionPolicy& ManagedNavigationProvider::policy() const noexcept {
    return policy_;
}

} // namespace beyond_the_stars::engine_detail
