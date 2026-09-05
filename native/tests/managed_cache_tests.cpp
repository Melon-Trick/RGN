#include <beyond_the_stars/navigation/engine/managed_navigation_provider.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <atomic>
#include <barrier>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <thread>
#include <utility>

namespace {
using namespace beyond_the_stars;
using engine_detail::ManagedNavigationProvider;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class CountingProvider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{-100, -100, -100}, {100, 100, 100}};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        ++calls;
        if (onQuery)
            onQuery();
        Path path;
        path.points = {{start}, {goal}};
        path.corridor.resize(3);
        path.volumeRevisions.resize(2);
        path.referenceFrameRevisions.resize(1);
        path.portalTraversals.resize(2);
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), "fixture"};
    }
    mutable std::atomic_size_t calls;
    std::function<void()> onQuery;
};
} // namespace

int main() {
    bool ok = true;
    const Vec3 start{0, 0, 0};
    const Vec3 goal{5, 0, 0};
    const Aabb edit{{20, 20, 0}, {21, 21, 1}};
    auto provider = std::make_shared<CountingProvider>();
    ManagedNavigationProvider cache(provider, {}, 2, 1'000'000);
    const auto cold = cache.findPath(start, goal);
    const auto bytes = cache.cacheStats().retainedBytes;
    const auto& path = cold.path;
    const auto dynamicBytes =
        path.points.capacity() * sizeof(PathPoint)
        + path.corridor.capacity() * sizeof(NavigationPathCorridorSample)
        + path.volumeRevisions.capacity() * sizeof(PathVolumeRevision)
        + path.referenceFrameRevisions.capacity() * sizeof(PathReferenceFrameRevision)
        + path.portalTraversals.capacity() * sizeof(PathPortalTraversal);
    ok &= require(cold && pathDynamicStorageBytes(path) == dynamicBytes && bytes > dynamicBytes,
                  "all path buffers and entry overhead must count toward retained bytes");
    ok &= require(cache.findPath(start, goal) && provider->calls == 1
                      && cache.cacheStats().retainedBytes == bytes,
                  "cache hits must preserve accounting without invoking the provider");
    static_cast<void>(cache.findPath(start, {6, 0, 0}));
    static_cast<void>(cache.findPath(start, goal));
    static_cast<void>(cache.findPath(start, {7, 0, 0}));
    const auto callsBeforeHit = provider->calls.load();
    static_cast<void>(cache.findPath(start, goal));
    ok &= require(provider->calls == callsBeforeHit && cache.cacheStats().entries == 2
                      && cache.cacheStats().evictions == 1,
                  "LRU promotion must retain the recently used entry");
    cache.invalidate({{101, 101, 101}, {102, 102, 102}});
    ok &= require(cache.cacheStats().entries == 2, "unrelated providers remain cached");
    cache.invalidate(edit);
    ok &= require(cache.cacheStats().entries == 0 && cache.cacheStats().retainedBytes == 0,
                  "an opening away from the old path must invalidate provider-local optimality");

    ManagedNavigationProvider bounded(provider, {}, 100, bytes * 2 - 1);
    for (int index = 1; index <= 50; ++index) {
        const auto result = bounded.findPath(start, {static_cast<float>(index), 0, 0});
        ok &= require(result && bounded.cacheStats().entries == 1
                          && bounded.cacheStats().retainedBytes <= bytes * 2 - 1,
                      "byte budget must evict even when the entry-count limit is not reached");
    }
    ManagedNavigationProvider oversized(provider, {}, 2, bytes - 1);
    ok &= require(oversized.findPath(start, goal) && oversized.cacheStats().entries == 0,
                  "oversized results are returned intact without being retained");
    ManagedNavigationProvider disabled(provider, {}, 2, 0);
    ok &= require(disabled.findPath(start, goal) && disabled.cacheStats().retainedBytes == 0,
                  "a zero byte budget disables retention");
    QueryOptions invalid;
    invalid.traversal.agentRadius = std::numeric_limits<float>::quiet_NaN();
    ok &= require(cache.findPath(start, goal, invalid).status == PathStatus::invalidRequest,
                  "cached queries may not bypass option validation");

    // Deterministic interleaving, no sleep or timing-dependent race reproduction.
    auto delayed = std::make_shared<CountingProvider>();
    std::barrier rendezvous(2);
    delayed->onQuery = [&] {
        rendezvous.arrive_and_wait();
        rendezvous.arrive_and_wait();
    };
    ManagedNavigationProvider racing(delayed, {}, 2, 1'000'000);
    std::thread worker([&] { static_cast<void>(racing.findPath(start, goal)); });
    rendezvous.arrive_and_wait();
    racing.invalidate(edit);
    rendezvous.arrive_and_wait();
    worker.join();
    ok &= require(racing.cacheStats().entries == 0,
                  "an in-flight result from an invalidated epoch must not repopulate the cache");

    std::barrier duplicates(3);
    delayed->onQuery = [&] { duplicates.arrive_and_wait(); };
    std::thread first([&] { static_cast<void>(racing.findPath(start, goal)); });
    std::thread second([&] { static_cast<void>(racing.findPath(start, goal)); });
    duplicates.arrive_and_wait();
    first.join();
    second.join();
    ok &= require(racing.cacheStats().entries == 1 && racing.cacheStats().retainedBytes == bytes,
                  "concurrent identical misses retain only one entry and charge it once");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
