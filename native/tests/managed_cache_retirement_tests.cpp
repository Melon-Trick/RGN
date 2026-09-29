#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <string_view>
#include <utility>

#include "allocation_failure.h"
namespace {
using namespace beyond_the_stars;
using engine_detail::ManagedNavigationProvider;
constexpr std::size_t memoryLimit = 1'000'000;
class Provider final : public INavigationProvider {
public:
    std::function<void()> onRelease;
    std::atomic_uint64_t version{1};
    mutable std::size_t queries{};
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{-10, -10, -10}, {10, 10, 10}};
    }
    std::uint64_t revision() const noexcept override {
        return version.load();
    }
    PathResult findPath(Vec3 a, Vec3 b, const QueryOptions&) const override {
        ++queries;
        Path path;
        path.points = {{a}, {b}};
        auto snapshot = std::shared_ptr<NavigationCorridorSnapshot>(
            new NavigationCorridorSnapshot, [this](const NavigationCorridorSnapshot* value) {
                if (onRelease)
                    onRelease();
                delete value;
            });
        snapshot->domain = domain();
        snapshot->source = 1;
        snapshot->vertices = {{-2, -2, 0}, {2, -2, 0}, {0, 2, 0}};
        snapshot->triangles = {{{0, 1, 2}}};
        snapshot->cells = {{1, 0, 3, 3, 0, 1, false}};
        if (!snapshot->valid())
            return {PathStatus::invalidRequest, {}, {}};
        path.topology = {{0, 1, std::move(snapshot)}};
        return {PathStatus::success, std::move(path), {}};
    }
};
bool warm(ManagedNavigationProvider& cache, float x = 0) {
    return bool(cache.findPath({x, 0, 0}, {1, 0, 0}));
}
std::size_t entrySize() {
    auto provider = std::make_shared<Provider>();
    ManagedNavigationProvider cache(provider, {}, 8, memoryLimit);
    if (!warm(cache))
        return 0;
    return cache.cacheStats().retainedBytes;
}
} // namespace
int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    if (argc != 2)
        return 2;
    const std::string_view mode(argv[1]);
    const auto bytes = entrySize();
    if (!bytes)
        return 3;
    auto provider = std::make_shared<Provider>();
    auto budget = engine_detail::makeNavigationRetentionState(
        mode == "global" ? bytes : memoryLimit, memoryLimit);
    auto cache = std::make_unique<ManagedNavigationProvider>(
        provider,
        NavigationRegionPolicy{},
        mode == "capacity" || mode == "reinsert" || mode == "refill" ? 1U : 8U,
        budget);
    if (!warm(*cache) || cache->cacheStats().entries != 1)
        return 4;
    auto* observed = cache.get();
    std::size_t released = 0;
    bool callbackValid = true;
    provider->onRelease = [&] {
        ++released;
        const auto stats = observed->cacheStats();
        // A superseded outer result is caller-owned: its later destruction sees the
        // reentrantly published cache, unlike the first retired entry (already removed).
        callbackValid = callbackValid
                        && (released == 1 ? stats.entries == 0
                                          : ((mode == "reinsert" || mode == "refill")
                                             && released == 2 && stats.entries == 1));
        if (mode == "reinsert" && released == 1)
            callbackValid = callbackValid && warm(*observed, 0.5F);
        if (mode == "refill")
            callbackValid = callbackValid && warm(*observed, -0.5F);
        if (mode == "destruction")
            callbackValid = callbackValid && !warm(*observed);
    };
    bool ok = true;
    if (mode == "invalidate")
        cache->invalidate(provider->bounds());
    else if (mode == "no-allocation") {
        allocation_failure::armPersistent();
        cache->invalidate(provider->bounds());
        const bool allocated = allocation_failure::disarm();
        ok = !allocated;
    } else if (mode == "revision") {
        ++provider->version;
        ok = warm(*cache);
    } else if (mode == "capacity" || mode == "reinsert" || mode == "refill") {
        ok = warm(*cache, 0.5F);
        ok = ok && cache->cacheStats().entries == 1;
        const auto queries = provider->queries;
        ok = ok && warm(*cache, mode == "refill" ? -0.5F : 0.5F) && provider->queries == queries;
    } else if (mode == "reserve" || mode == "resize" || mode == "reclaim") {
        if (mode == "reserve") {
            auto reservation = budget->reserve(memoryLimit);
            ok = bool(reservation);
        } else if (mode == "resize") {
            auto reservation = budget->reserve(0);
            ok = reservation && budget->resize(*reservation, memoryLimit);
        } else
            ok = budget->reclaim(memoryLimit);
        ok = ok && budget->retainedBudget->used() == 0;
    } else if (mode == "global") {
        auto other = std::make_shared<Provider>();
        ManagedNavigationProvider second(other, {}, 8, budget);
        ok = warm(second) && second.cacheStats().entries == 1 && cache->cacheStats().entries == 0;
    } else if (mode == "destruction")
        cache.reset();
    else
        return 5;
    const auto expected = (mode == "reinsert" || mode == "refill") ? 2U : 1U;
    ok = ok && released == expected && callbackValid;
    provider->onRelease = {};
    std::cout << "released=" << released << " callback=" << callbackValid << " result=" << ok
              << '\n';
    return ok ? 0 : 1;
}
