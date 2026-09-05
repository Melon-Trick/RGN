#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <mutex>

namespace beyond_the_stars::engine_detail {

/// Engine-owned provider decorator implementing radius-aware LOD admission and bounded caching.
/// Entry count AND retained payload bytes bound admission. Oversized results remain usable but
/// are not cached. Each provider-local invalidation advances an epoch: in-flight queries cannot
/// repopulate the cache afterward. Without a complete search-dependency certificate, a change
/// anywhere in a provider invalidates all its paths, including newly opened shorter alternatives.
/// LRU lookup is O(entries), promotion O(1); retained memory is O(byte budget), excluding allocator
/// metadata, the provider and caller-owned/in-flight query results. Tests: managed-cache.
class ManagedNavigationProvider final : public INavigationProvider {
public:
    ManagedNavigationProvider(std::shared_ptr<const INavigationProvider> provider,
                              NavigationRegionPolicy policy,
                              std::size_t defaultCacheCapacity,
                              std::size_t maximumCacheBytes);
    ~ManagedNavigationProvider() override;
    ManagedNavigationProvider(const ManagedNavigationProvider&) = delete;
    ManagedNavigationProvider& operator=(const ManagedNavigationProvider&) = delete;
    ManagedNavigationProvider(ManagedNavigationProvider&&) = delete;
    ManagedNavigationProvider& operator=(ManagedNavigationProvider&&) = delete;

    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] PathEstimate
    estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;

    void invalidate(Aabb changedBounds) const;
    [[nodiscard]] NavigationEngineCacheStats cacheStats() const noexcept;
    [[nodiscard]] const std::shared_ptr<const INavigationProvider>& provider() const noexcept;
    [[nodiscard]] const NavigationRegionPolicy& policy() const noexcept;

private:
    struct CacheKey {
        Vec3 start{};
        Vec3 goal{};
        QueryPathPolicy policy;

        bool operator==(const CacheKey&) const noexcept = default;
    };

    struct CacheEntry {
        CacheKey key;
        PathResult result;
        std::size_t bytes{};
    };

    [[nodiscard]] bool compatible(const QueryOptions& options) const noexcept;
    [[nodiscard]] bool cacheable(const QueryOptions& options) const noexcept;
    [[nodiscard]] CacheKey key(Vec3 start, Vec3 goal, const QueryOptions& options) const noexcept;
    void applySelectionCost(PathResult& result) const noexcept;

    std::shared_ptr<const INavigationProvider> provider_;
    NavigationRegionPolicy policy_;
    std::size_t cacheCapacity_{};
    std::size_t maximumCacheBytes_{};
    mutable std::mutex cacheMutex_;
    mutable std::list<CacheEntry> cache_;
    mutable std::size_t retainedBytes_{};
    mutable std::uint64_t epoch_{};
    mutable std::atomic_uint64_t hits_;
    mutable std::atomic_uint64_t misses_;
    mutable std::atomic_uint64_t evictions_;
    mutable std::atomic_uint64_t invalidations_;
};

} // namespace beyond_the_stars::engine_detail
