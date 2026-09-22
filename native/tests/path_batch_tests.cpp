#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/queries/navigation_path_batch.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void compare(const std::shared_ptr<const INavigationProvider>& provider, Vec3 a, Vec3 b) {
    for (const std::size_t workers : {1U, 2U, 4U}) {
        NavigationPathBatch batch(provider, NavigationPathBatchSettings{}.workers(workers));
        QueryOptions options;
        options.postProcessing.corridor(256);
        for (int i = 0; i < 24; ++i)
            require(batch.add(i % 2 ? b : a, i % 2 ? a : b, options), "admit requests");
        require(!batch.result(0) && batch.size() == 24, "prepared batch state");
        require(batch.execute() && !batch.execute() && !batch.add(a, b), "one-shot batch");
        for (std::size_t i = 0; i < batch.size(); ++i) {
            const auto reference = provider->findPath(i % 2 ? b : a, i % 2 ? a : b, options);
            const auto* result = batch.result(i);
            require(reference.status == PathStatus::success, "reference must reach destination");
            require(result && result->status == reference.status, "stable indexed result status");
            require(result->path.cost == reference.path.cost
                        && result->path.length == reference.path.length
                        && result->path.points.size() == reference.path.points.size()
                        && result->path.topology.size() == reference.path.topology.size(),
                    "same complete path metrics");
            for (std::size_t j = 0; j < result->path.points.size(); ++j)
                require(result->path.points[j].position == reference.path.points[j].position,
                        "identical route order");
        }
        require(!batch.result(24), "bounded indexing");
    }
}
class ControlledProvider final : public INavigationProvider {
public:
    mutable std::atomic_uint64_t generation{1};
    mutable std::atomic_bool entered;
    bool mutate{}, unavailable{}, block{};
    NavDomain domain() const noexcept override {
        return navigation_domains::volume;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {8, 8, 8}};
    }
    std::optional<std::uint64_t> queryRevision() const noexcept override {
        return unavailable ? std::nullopt : std::optional{generation.load()};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        entered = true;
        while (block && !options.execution.cancellationRequested())
            std::this_thread::yield();
        if (mutate)
            ++generation;
        PathResult result{PathStatus::success, {}, {}};
        result.path.points = {{start}, {goal}};
        return result;
    }
};
void controls() {
    auto provider = std::make_shared<ControlledProvider>();
    NavigationPathBatch cancelled(provider);
    require(cancelled.add({}, {1, 1, 1}), "cancel admission");
    cancelled.cancel();
    require(cancelled.execute() && cancelled.result(0)->status == PathStatus::cancelled
                && !provider->entered,
            "cancel before execution avoids provider");
    NavigationPathBatch limited(
        provider, NavigationPathBatchSettings{}.queries(1).resultBytes(sizeof(PathResult)));
    require(limited.add({}, {1, 1, 1}) && !limited.add({}, {}), "request quota");
    require(limited.execute() && limited.result(0)->status == PathStatus::budgetExceeded
                && limited.result(0)->path.empty(),
            "oversized result discarded");
    provider->mutate = true;
    NavigationPathBatch stale(provider);
    require(stale.add({}, {1, 1, 1}) && stale.add({}, {2, 2, 2}) && stale.execute(),
            "mutation batch");
    require(stale.result(0)->status == PathStatus::staleVolume && stale.result(1)->path.empty(),
            "no mixed generation publication");
    provider->unavailable = true;
    provider->entered = false;
    NavigationPathBatch missing(provider);
    require(missing.add({}, {}) && missing.execute()
                && missing.result(0)->status == PathStatus::staleVolume && !provider->entered,
            "unavailable revision is not zero");
    provider->unavailable = false;
    provider->mutate = false;
    provider->block = true;
    NavigationPathBatch running(provider);
    require(running.add({}, {1, 1, 1}), "running admission");
    std::jthread worker([&] { require(running.execute(), "execute cancellation"); });
    while (!provider->entered)
        std::this_thread::yield();
    running.cancel();
    worker.join();
    require(running.result(0)->status == PathStatus::cancelled, "in-flight cancellation wins");
    provider->block = false;
    NavigationPathBatch invalid(provider);
    auto expired = QueryOptions{};
    expired.execution.deadline = std::chrono::steady_clock::time_point::min();
    require(invalid.add({std::numeric_limits<float>::quiet_NaN(), 0, 0}, {})
                && invalid.add({}, {}, expired) && invalid.add({}, {1, 1, 1}) && invalid.execute(),
            "mixed statuses");
    require(invalid.result(0)->status == PathStatus::invalidRequest
                && invalid.result(1)->status == PathStatus::timedOut
                && invalid.result(2)->status == PathStatus::success,
            "individual outcomes preserved");
}
} // namespace
int main() {
    try {
        const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 4096});
        require(static_cast<bool>(built), "volume build");
        compare(std::make_shared<VolumeNavigationProvider>(built.volume->immutableSnapshot()),
                {1.5F, 1.5F, 1.5F},
                {6.5F, 6.5F, 6.5F});
        TriangleSoup mesh(std::vector<Triangle>{{{0, 0, 0}, {16, 0, 0}, {16, 16, 0}},
                                                {{0, 0, 0}, {16, 16, 0}, {0, 16, 0}}});
        auto surface = std::make_shared<SurfaceNavigationProvider>();
        require(static_cast<bool>(surface->build(mesh)), "surface build");
        compare(surface, {2, 3, 0}, {13, 12, 0});
#if defined(BEYONDTHESTARS_HAS_GROUND)
        auto ground = std::make_shared<GroundNavigationProvider>();
        require(static_cast<bool>(ground->build(mesh, {{0, 0, -1}, {16, 16, 2}})), "ground build");
        compare(ground, {2, 3, 0}, {13, 12, 0});
        TriangleSoup ring;
        const auto rectangle = [&](float x0, float y0, float x1, float y1) {
            ring.add({{x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}});
            ring.add({{x0, y0, 0}, {x1, y1, 0}, {x0, y1, 0}});
        };
        rectangle(0, 0, 16, 5);
        rectangle(0, 11, 16, 16);
        rectangle(0, 5, 5, 11);
        rectangle(11, 5, 16, 11);
        require(static_cast<bool>(ground->build(ring, {{0, 0, -1}, {16, 16, 2}})),
                "reentrant obstacle build");
        auto callbacks = std::make_shared<NavigationQueryCallbacks>();
        bool nested{};
        callbacks->filter([&](const QueryPolicyContext& context) {
            if (!nested && context.fromReference != 0) {
                nested = true;
                QueryOptions denied;
                denied.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
                const auto deniedResult = ground->findPath({13, 12, 0}, {2, 3, 0}, denied);
                if (deniedResult.status != PathStatus::budgetExceeded)
                    std::cerr << "nested budget status=" << static_cast<int>(deniedResult.status)
                              << " " << deniedResult.message << '\n';
                require(deniedResult.status == PathStatus::budgetExceeded,
                        "reentrant Ground scratch must respect query budget");
                require(ground->findPath({13, 12, 0}, {2, 3, 0}).status == PathStatus::success,
                        "reentrant Ground query uses private scratch without deadlock");
            }
            return true;
        });
        QueryOptions reentrant;
        reentrant.customPolicy(callbacks);
        const auto outer = ground->findPath({2, 3, 0}, {13, 12, 0}, reentrant);
        if (outer.status != PathStatus::success)
            std::cerr << outer.message << '\n';
        require(outer.status == PathStatus::success && nested,
                "outer Ground route survives nested query");
#endif
        controls();
        std::cout << "Native path batch contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
