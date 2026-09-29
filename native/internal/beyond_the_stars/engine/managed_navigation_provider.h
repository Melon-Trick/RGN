#pragma once

#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars::engine_detail {

class ManagedNavigationProvider;

/// Shared retained-payload admission for one Engine. The lock protects all participating caches.
/// Nonempty providers are ordered by their latest cache access; pressure evicts the least-recent
/// provider's oldest entry. Query computation never holds this lock. Not a process-memory limit.
struct NavigationRetentionState {
    explicit NavigationRetentionState(std::size_t limitBytes,
                                      std::shared_ptr<RetainedMemoryBudget> shared = {})
        : maximumBytes(limitBytes),
          retainedBudget(shared ? std::move(shared)
                                : std::make_shared<RetainedMemoryBudget>(limitBytes)) {}

    const std::size_t maximumBytes;
    std::shared_ptr<RetainedMemoryBudget> retainedBudget;
    std::size_t retainedBytes{};
    std::size_t retainedEntries{};
    std::mutex mutex;
    std::list<const ManagedNavigationProvider*> recentProviders;
    [[nodiscard]] std::optional<RetainedMemoryBudget::Reservation> reserve(std::size_t bytes);
    bool resize(RetainedMemoryBudget::Reservation& reservation, std::size_t bytes);
    bool reclaim(std::size_t bytes);
};

/// Wires mandatory payload admission to optional cache eviction without a lifetime cycle.
[[nodiscard]] std::shared_ptr<NavigationRetentionState>
makeNavigationRetentionState(std::size_t maximumCacheBytes, std::size_t maximumRetainedBytes);

/// Engine-owned provider decorator implementing radius-aware LOD admission and bounded caching.
/// Per-provider entry count AND Engine-wide retained payload bytes bound admission. Oversized
/// results remain usable but are not cached. Each provider-local invalidation advances an epoch:
/// in-flight queries cannot repopulate the cache afterward. Without a complete search-dependency
/// certificate, a change anywhere in a provider invalidates all its paths, including newly opened
/// shorter alternatives. Publication revisions are sampled outside retention locks. Cache keys
/// retain the revision so publication racing admission cannot reuse an old entry as a new one.
/// Local lookup is O(provider entries), promotion O(1); cross-provider
/// eviction is O(evicted entries). Retained payload across participating providers is O(byte
/// budget), excluding allocator metadata, the provider and caller-owned/in-flight query results.
/// Tests: managed-cache.
class ManagedNavigationProvider final : public INavigationProvider {
public:
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override {
        return provider_ ? provider_->inspect(settings) : INavigationProvider::inspect(settings);
    }
    ManagedNavigationProvider(std::shared_ptr<const INavigationProvider> provider,
                              NavigationRegionPolicy policy,
                              std::size_t defaultCacheCapacity,
                              std::size_t maximumCacheBytes);
    ManagedNavigationProvider(std::shared_ptr<const INavigationProvider> provider,
                              NavigationRegionPolicy policy,
                              std::size_t defaultCacheCapacity,
                              std::shared_ptr<NavigationRetentionState> budget);
    ~ManagedNavigationProvider() override;
    ManagedNavigationProvider(const ManagedNavigationProvider&) = delete;
    ManagedNavigationProvider& operator=(const ManagedNavigationProvider&) = delete;
    ManagedNavigationProvider(ManagedNavigationProvider&&) = delete;
    ManagedNavigationProvider& operator=(ManagedNavigationProvider&&) = delete;

    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    [[nodiscard]] NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const override;
    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] std::uint64_t revision() const noexcept override;
    [[nodiscard]] std::optional<std::uint64_t> queryRevision() const noexcept override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] PathEstimate
    estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const override;

    void invalidate(Aabb changedBounds) const;
    [[nodiscard]] NavigationEngineCacheStats cacheStats() const noexcept;
    [[nodiscard]] const std::shared_ptr<const INavigationProvider>& provider() const noexcept;
    [[nodiscard]] const NavigationRegionPolicy& policy() const noexcept;

private:
    friend struct NavigationRetentionState;
    struct CacheKey {
        Vec3 start{};
        Vec3 goal{};
        QueryPathPolicy policy;
        std::uint64_t revision{};

        bool operator==(const CacheKey&) const noexcept = default;
    };

    struct CacheEntry {
        // Destroy the lease last: accounting must cover the buffers until they are freed.
        RetainedMemoryBudget::Reservation reservation;
        CacheKey key;
        PathResult result;
        std::size_t bytes{};
    };

    [[nodiscard]] bool compatible(const QueryOptions& options) const noexcept;
    [[nodiscard]] bool cacheable(const QueryOptions& options) const noexcept;
    [[nodiscard]] CacheKey
    key(Vec3 start, Vec3 goal, const QueryOptions& options, std::uint64_t revision) const noexcept;
    struct RoutingGraph;
    [[nodiscard]] static PathResult
    finalizePath(PathResult result, float scale, const RetainedMemoryBudget& budget);
    // A nonempty cache owns one recentProviders node. Retirement publishes accounting while
    // locked, then temporarily unlocks to destroy payloads; callers revalidate after callbacks.
    void touchCache() const noexcept;
    void evictOldest(std::unique_lock<std::mutex>& lock) const noexcept;
    void clearCache(std::unique_lock<std::mutex>& lock) const noexcept;
    void observeRevision(std::uint64_t revision, std::unique_lock<std::mutex>& lock) const noexcept;

    std::shared_ptr<const INavigationProvider> provider_;
    NavigationRegionPolicy policy_;
    std::size_t cacheCapacity_{};
    std::shared_ptr<NavigationRetentionState> budget_;
    mutable std::list<const ManagedNavigationProvider*>::iterator budgetPosition_;
    mutable std::list<CacheEntry> cache_;
    mutable std::size_t retainedBytes_{};
    mutable std::uint64_t epoch_{};
    mutable bool retiring_{};
    mutable std::uint64_t observedRevision_{};
    mutable std::atomic_uint64_t hits_;
    mutable std::atomic_uint64_t misses_;
    mutable std::atomic_uint64_t evictions_;
    mutable std::atomic_uint64_t invalidations_;
};

} // namespace beyond_the_stars::engine_detail
