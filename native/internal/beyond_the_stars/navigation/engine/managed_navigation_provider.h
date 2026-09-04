#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>

namespace beyond_the_stars::engine_detail {

/// Engine-owned provider decorator implementing radius-aware LOD admission and bounded caching.
class ManagedNavigationProvider final : public INavigationProvider {
public:
    ManagedNavigationProvider(std::shared_ptr<const INavigationProvider> provider,
                              NavigationRegionPolicy policy,
                              std::size_t defaultCacheCapacity);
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
        Aabb queryBounds{};
        PathResult result;
    };

    [[nodiscard]] bool compatible(const QueryOptions& options) const noexcept;
    [[nodiscard]] bool cacheable(const QueryOptions& options) const noexcept;
    [[nodiscard]] CacheKey key(Vec3 start, Vec3 goal, const QueryOptions& options) const noexcept;
    void applySelectionCost(PathResult& result) const noexcept;

    std::shared_ptr<const INavigationProvider> provider_;
    NavigationRegionPolicy policy_;
    std::size_t cacheCapacity_{};
    mutable std::mutex cacheMutex_;
    mutable std::deque<CacheEntry> cache_;
    mutable std::atomic_uint64_t hits_;
    mutable std::atomic_uint64_t misses_;
    mutable std::atomic_uint64_t evictions_;
    mutable std::atomic_uint64_t invalidations_;
};

} // namespace beyond_the_stars::engine_detail
