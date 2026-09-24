#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <atomic>
#include <barrier>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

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
    std::uint64_t revision() const noexcept override {
        return publishedRevision.load(std::memory_order_acquire);
    }
    std::optional<std::uint64_t> queryRevision() const noexcept override {
        return revisionAvailable ? std::optional{revision()} : std::nullopt;
    }
    std::atomic_bool revisionAvailable{true};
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
        if (snapshot)
            path.topology = {{0, 1, snapshot}};
        return {PathStatus::success, std::move(path), "fixture"};
    }
    mutable std::atomic_size_t calls;
    std::atomic_uint64_t publishedRevision;
    std::function<void()> onQuery;
    std::shared_ptr<const NavigationCorridorSnapshot> snapshot;
};

bool volumePublicationInvalidatesCache() {
    auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0});
    if (!require(static_cast<bool>(built), "volume cache fixture"))
        return false;
    auto provider = std::make_shared<VolumeNavigationProvider>(built.volume);
    ManagedNavigationProvider cache(provider, {}, 8, 1'000'000);
    const Vec3 start{1.5F, 3.5F, 3.5F}, goal{6.5F, 3.5F, 3.5F};
    const auto initial = cache.findPath(start, goal);
    if (!require(initial && cache.findPath(start, goal) && cache.cacheStats().hits == 1,
                 "volume cache warmed"))
        return false;
    const auto revision = provider->queryRevision();
    if (!require(built.volume->setOccupied(Aabb{{3, 0, 0}, {4, 8, 8}}, true) > 0,
                 "full wall inserted"))
        return false;
    return require(provider->queryRevision() != revision && !cache.findPath(start, goal),
                   "volume mutation must invalidate both generation and cached route");
}

bool framedPublicationInvalidatesCache() {
    auto provider = std::make_shared<CountingProvider>();
    auto frame =
        std::make_shared<NavigationReferenceFrameProvider>(1, provider, NavigationTransform{});
    ManagedNavigationProvider cache(frame, {}, 8, 1'000'000);
    const Vec3 start{0, 0, 0}, goal{5, 0, 0};
    bool ok =
        require(cache.findPath(start, goal) && cache.findPath(start, goal) && provider->calls == 1,
                "framed warm cache");
    NavigationTransform moved;
    moved.translation = {3, 0, 0};
    ok &= require(frame->update(moved) && cache.findPath(start, goal) && provider->calls == 2,
                  "frame publication must invalidate cached world-space paths");
    ++provider->publishedRevision;
    ok &= require(cache.findPath(start, goal) && provider->calls == 3,
                  "local publication must invalidate the framed cache");
    provider->revisionAvailable = false;
    ok &= require(!cache.findPath(start, goal) && !frame->queryRevision(),
                  "frame must propagate a failed local revision");
    return ok;
}

bool publicationInvalidatesCache() {
    auto provider = std::make_shared<CountingProvider>();
    ManagedNavigationProvider cache(provider, {}, 8, 1'000'000);
    const Vec3 start{0, 0, 0};
    const Vec3 goal{5, 0, 0};
    bool ok =
        require(cache.findPath(start, goal) && cache.findPath(start, goal) && provider->calls == 1,
                "unchanged provider revisions must retain warm cache hits");
    provider->revisionAvailable = false;
    ok &= require(!cache.findPath(start, goal) && provider->calls == 1,
                  "failed revision zero must not reuse a warm cache entry");
    provider->revisionAvailable = true;
    provider->publishedRevision = 1;
    ok &= require(cache.revision() == 1 && cache.findPath(start, goal) && provider->calls == 2
                      && cache.cacheStats().invalidations == 1 && cache.cacheStats().entries == 1,
                  "publication without an explicit host notification must evict the old path");

    // Hold an old miss across publication and a completed newer query. The old completion must
    // neither purge the current entry nor populate the cache again. No timing/sleep dependency.
    std::barrier gate(2);
    provider->onQuery = [&] {
        if (provider->calls == 3) {
            gate.arrive_and_wait();
            gate.arrive_and_wait();
        }
    };
    std::thread old([&] { static_cast<void>(cache.findPath(start, {6, 0, 0})); });
    gate.arrive_and_wait();
    provider->publishedRevision = 2;
    ok &= require(cache.findPath(start, goal).status == PathStatus::success,
                  "new snapshot query must complete while the old snapshot is retained");
    gate.arrive_and_wait();
    old.join();
    provider->onQuery = {};
    ok &= require(cache.cacheStats().entries == 1 && cache.findPath(start, goal)
                      && provider->calls == 4,
                  "late old queries must not displace or repopulate the current generation");

    // Publication inside the only in-flight query must also prevent admission even if nobody
    // queried the new revision yet (the host does not poll cache state to make it correct).
    provider->onQuery = [&] { ++provider->publishedRevision; };
    static_cast<void>(cache.findPath(start, {7, 0, 0}));
    ok &= require(cache.cacheStats().entries == 0,
                  "revision changes during computation must prevent stale cache admission");
    return ok;
}

bool reservationOwnership() {
    using beyond_the_stars::RetainedMemoryBudget;
    RetainedMemoryBudget budget(100);
    auto first = budget.reserve(60);
    auto second = budget.reserve(40);
    bool ok = require(first && second && budget.used() == 100 && !budget.reserve(1),
                      "shared reservations must reject aggregate overcommit");
    if (!first || !second)
        return false;
    ok &= require(!first->resize(61) && first->bytes() == 60 && budget.used() == 100,
                  "failed reservation growth must preserve ownership and counters");
    first.reset();
    ok &= require(second->resize(80) && budget.used() == 80,
                  "destroyed owners must release room for surviving owners");
    RetainedMemoryBudget::Reservation moved = std::move(*second);
    second.reset();
    ok &= require(budget.used() == 80 && moved.resize(0) && budget.used() == 0,
                  "moves must transfer reservations without double release");
    ok &= require(!budget.reserve(std::numeric_limits<std::size_t>::max()),
                  "reservation arithmetic must not wrap at size_t limits");
    RetainedMemoryBudget::Reservation survivor;
    {
        RetainedMemoryBudget temporary(8);
        auto lease = temporary.reserve(8);
        survivor = std::move(*lease);
    }
    ok &= require(survivor.resize(4), "storage leases must outlive the creating budget facade");
    std::atomic_bool concurrentOk{true};
    std::vector<std::thread> threads;
    threads.reserve(8);
    for (int worker = 0; worker < 8; ++worker)
        threads.emplace_back([&] {
            for (int iteration = 0; iteration < 200; ++iteration) {
                auto lease = budget.reserve(20);
                if (budget.used() > budget.maximum())
                    concurrentOk = false;
                std::this_thread::yield();
            }
        });
    for (auto& thread : threads)
        thread.join();
    return require(concurrentOk && budget.used() == 0,
                   "concurrent retention must neither overcommit nor leak")
           && ok;
}

bool sharedPayloadOwnership() {
    auto payload = std::make_shared<const int>(42);
    RetainedMemoryBudget calibration(std::numeric_limits<std::size_t>::max());
    auto calibrated = calibration.retainShared(payload, sizeof(int));
    const auto bytes = calibration.used();
    bool ok = require(calibrated && bytes > sizeof(int), "shared admission includes owner payload");
    RetainedMemoryBudget budget(bytes);
    constexpr std::size_t workerCount = 8;
    std::vector<std::shared_ptr<const int>> aliases(workerCount);
    std::vector<std::thread> workers;
    workers.reserve(workerCount);
    std::barrier rendezvous(static_cast<std::ptrdiff_t>(workerCount + 1));
    for (std::size_t index = 0; index < workerCount; ++index)
        workers.emplace_back([&, index] {
            rendezvous.arrive_and_wait();
            aliases[index] = budget.retainShared(payload, sizeof(int));
        });
    rendezvous.arrive_and_wait();
    for (auto& worker : workers)
        worker.join();
    for (const auto& alias : aliases)
        ok &= require(alias && alias.get() == payload.get() && *alias == 42,
                      "concurrent admission shares one immutable payload at exact capacity");
    ok &= require(budget.used() == bytes && budget.sharedPayloadCount() == 1,
                  "concurrent aliases must charge one owner, not one per query");
    ok &= require(!budget.retainShared(payload, sizeof(int) + 1) && budget.used() == bytes,
                  "a conflicting immutable extent must not silently undercount payload");
    auto survivor = aliases.front();
    aliases.clear();
    ok &= require(budget.used() == bytes, "the final exported alias must retain admission");
    survivor.reset();
    ok &= require(budget.used() == 0 && budget.sharedPayloadCount() == 0,
                  "last-owner destruction must remove admission and the registry entry");
    for (int index = 0; index < 100; ++index) {
        auto temporary = budget.retainShared(std::make_shared<const int>(index), sizeof(int));
        ok &= require(temporary != nullptr, "successive independent payloads must reuse admission");
        temporary.reset();
        ok &= require(budget.used() == 0 && budget.sharedPayloadCount() == 0,
                      "expired shared entries must not accumulate");
    }
    ok &= require(!budget.retainShared(payload, std::numeric_limits<std::size_t>::max()),
                  "shared owner overhead must reject arithmetic overflow");
    std::weak_ptr<const int> lifetime;
    {
        RetainedMemoryBudget temporary(bytes);
        auto source = std::make_shared<const int>(7);
        lifetime = source;
        survivor = temporary.retainShared(source, sizeof(int));
    }
    ok &= require(survivor && !lifetime.expired(), "shared aliases must outlive the budget facade");
    survivor.reset();
    return require(lifetime.expired(), "a surviving registry must not create an ownership cycle")
           && ok;
}

bool sharedCorridorCaching() {
    auto provider = std::make_shared<CountingProvider>();
    auto snapshot = std::make_shared<NavigationCorridorSnapshot>();
    snapshot->vertices.resize(128);
    provider->snapshot = snapshot;
    auto state = engine_detail::makeNavigationRetentionState(1'000'000, 1'000'000);
    ManagedNavigationProvider cache(provider, {}, 8, state);
    auto first = cache.findPath({0, 0, 0}, {1, 0, 0});
    const auto oneEntryBytes = cache.cacheStats().retainedBytes;
    const auto oneUsed = state->retainedBudget->used();
    auto second = cache.findPath({0, 0, 0}, {2, 0, 0});
    const auto twoUsed = state->retainedBudget->used();
    bool ok = require(first && second && cache.cacheStats().entries == 2
                          && state->retainedBudget->sharedPayloadCount() == 1
                          && twoUsed - oneUsed == oneEntryBytes - snapshot->storageBytes(),
                      "cache entries retain owned arrays but share their corridor charge");
    cache.invalidate(provider->bounds());
    const auto pinnedBytes = state->retainedBudget->used();
    ok &= require(cache.cacheStats().retainedBytes == 0 && pinnedBytes > 0 && pinnedBytes < oneUsed,
                  "cache invalidation must not uncharge externally retained corridor views");
    first = {};
    ok &= require(state->retainedBudget->used() == pinnedBytes, "one route keeps the shared lease");
    second = {};
    ok &= require(state->retainedBudget->used() == 0
                      && state->retainedBudget->sharedPayloadCount() == 0,
                  "all exported routes released must balance corridor admission");
    auto exact = engine_detail::makeNavigationRetentionState(0, pinnedBytes);
    ManagedNavigationProvider uncached(provider, {}, 8, exact);
    auto result = uncached.findPath({0, 0, 0}, {1, 0, 0});
    ok &= require(result && uncached.cacheStats().entries == 0
                      && exact->retainedBudget->used() == pinnedBytes,
                  "mandatory corridor ownership remains budgeted with caching disabled");
    auto insufficient = engine_detail::makeNavigationRetentionState(0, pinnedBytes - 1);
    ManagedNavigationProvider rejected(provider, {}, 8, insufficient);
    const auto failure = rejected.findPath({0, 0, 0}, {1, 0, 0});
    ok &= require(failure.status == PathStatus::budgetExceeded && failure.path.empty()
                      && insufficient->retainedBudget->used() == 0,
                  "mandatory corridor admission failure must not return an unbudgeted route");
    // Reclamation destroys a different shared corridor owner. No registry/cache lock inversion.
    auto pressure = engine_detail::makeNavigationRetentionState(1'000'000, oneUsed);
    ManagedNavigationProvider pressured(provider, {}, 8, pressure);
    static_cast<void>(pressured.findPath({0, 0, 0}, {1, 0, 0}));
    provider->snapshot = std::make_shared<NavigationCorridorSnapshot>(*snapshot);
    const auto replacement = pressured.findPath({0, 0, 0}, {2, 0, 0});
    return require(replacement && pressured.cacheStats().evictions == 1
                       && pressure->retainedBudget->used() == oneUsed
                       && pressure->retainedBudget->sharedPayloadCount() == 1,
                   "shared admission must reclaim optional cache without deadlock or double charge")
           && ok;
}

bool sharedBudgets(std::size_t entryBytes) {
    bool ok = true;
    constexpr std::size_t regionCount = 16;
    const Vec3 start{0, 0, 0};
    const Vec3 goal{5, 0, 0};
    auto provider = std::make_shared<CountingProvider>();
    auto budget = std::make_shared<engine_detail::NavigationRetentionState>(entryBytes * 2);
    std::vector<std::unique_ptr<ManagedNavigationProvider>> independent;
    std::vector<std::unique_ptr<ManagedNavigationProvider>> shared;
    std::size_t independentBytes = 0;
    for (std::size_t index = 0; index < regionCount; ++index) {
        independent.push_back(std::make_unique<ManagedNavigationProvider>(
            provider, NavigationRegionPolicy{}, 10, entryBytes * 2));
        shared.push_back(std::make_unique<ManagedNavigationProvider>(
            provider, NavigationRegionPolicy{}, 10, budget));
        const auto before = independent.back()->findPath(start, goal);
        const auto after = shared.back()->findPath(start, goal);
        independentBytes += independent.back()->cacheStats().retainedBytes;
        ok &= require(before && after && before.path.length == after.path.length
                          && before.path.cost == after.path.cost
                          && after.path.points.size() == before.path.points.size()
                          && after.path.points.back().position == goal
                          && budget->retainedBytes <= budget->maximumBytes,
                      "a shared cache ceiling must not change or reject computed paths");
    }
    ok &= require(independentBytes == regionCount * entryBytes
                      && budget->retainedBytes == 2 * entryBytes && budget->retainedEntries == 2,
                  "region count must not multiply the Engine retained-path envelope");
    std::cout << "cache_regions=" << regionCount
              << " independent_retained_bytes=" << independentBytes
              << " shared_retained_bytes=" << budget->retainedBytes << '\n';
    shared.clear();
    ok &= require(budget->retainedBytes == 0 && budget->retainedEntries == 0
                      && budget->recentProviders.empty(),
                  "destroyed caches must release shared accounting");
    ok &= require(budget->retainedBudget->used() == 0,
                  "cache destruction must also release the shared payload ledger");

    auto first =
        std::make_unique<ManagedNavigationProvider>(provider, NavigationRegionPolicy{}, 10, budget);
    ManagedNavigationProvider second(provider, {}, 10, budget);
    ManagedNavigationProvider third(provider, {}, 10, budget);
    static_cast<void>(first->findPath(start, goal));
    static_cast<void>(second.findPath(start, goal));
    {
        auto pinned = budget->reserve(entryBytes);
        ok &= require(
            pinned && budget->retainedEntries == 1
                && budget->retainedBudget->used() == 2 * entryBytes,
            "pinned retained storage must reclaim optional cache entries under shared pressure");
    }
    static_cast<void>(first->findPath(start, goal));
    static_cast<void>(third.findPath(start, goal));
    ok &= require(first->cacheStats().entries == 1 && second.cacheStats().entries == 0
                      && second.cacheStats().evictions == 1 && third.cacheStats().entries == 1,
                  "global pressure must evict the oldest entry of the least-recent provider");
    third.invalidate({{20, 20, 0}, {21, 21, 1}});
    ok &= require(budget->retainedBytes == entryBytes && first->cacheStats().entries == 1,
                  "regional invalidation must release only its own shared charge");
    first.reset();
    ok &= require(budget->retainedBytes == 0 && budget->recentProviders.empty(),
                  "removing the final owner must leave no dangling eviction node");

    std::barrier startQueries(static_cast<std::ptrdiff_t>(regionCount + 1));
    std::atomic_bool validResults{true};
    std::vector<std::thread> workers;
    workers.reserve(regionCount);
    for (std::size_t index = 0; index < regionCount; ++index)
        shared.push_back(std::make_unique<ManagedNavigationProvider>(
            provider, NavigationRegionPolicy{}, 10, budget));
    for (std::size_t index = 0; index < regionCount; ++index) {
        workers.emplace_back([&, index] {
            startQueries.arrive_and_wait();
            for (int query = 1; query <= 50; ++query) {
                const Vec3 target{static_cast<float>(query), 0, 0};
                const auto result = shared[index]->findPath(start, target);
                if (!result || result.path.points.back().position != target)
                    validResults = false;
                std::scoped_lock lock(budget->mutex);
                if (budget->retainedBytes > budget->maximumBytes || budget->retainedEntries > 2)
                    validResults = false;
            }
        });
    }
    startQueries.arrive_and_wait();
    for (auto& worker : workers)
        worker.join();
    ok &= require(validResults,
                  "parallel regional admissions must preserve the shared ceiling and results");
    shared.clear();
    ok &= require(budget->retainedBytes == 0 && budget->retainedEntries == 0,
                  "parallel evictions must balance every retained entry on destruction");
    return ok;
}
} // namespace

int main() {
    if (!volumePublicationInvalidatesCache())
        return EXIT_FAILURE;
    bool ok = true;
    const Vec3 start{0, 0, 0};
    const Vec3 goal{5, 0, 0};
    const Aabb edit{{20, 20, 0}, {21, 21, 1}};
    auto provider = std::make_shared<CountingProvider>();
    ManagedNavigationProvider cache(provider, {}, 2, 1'000'000);
    const auto cold = cache.findPath(start, goal);
    const auto bytes = cache.cacheStats().retainedBytes;
    ok &= reservationOwnership();
    ok &= publicationInvalidatesCache();
    ok &= framedPublicationInvalidatesCache();
    ok &= sharedPayloadOwnership();
    ok &= sharedCorridorCaching();
    ok &= sharedBudgets(bytes);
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
