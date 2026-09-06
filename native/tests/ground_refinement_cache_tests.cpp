#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <semaphore>
#include <thread>

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

// Exercise real native publication without a production hook or timing-dependent fast/slow build.
// Pin spare admission until the fine worker requests reclamation, then release it on command.
class GatedBudget final : public RetainedMemoryBudget {
public:
    explicit GatedBudget(std::size_t coarseBytes) : RetainedMemoryBudget(4'000'000) {
        pinned = tryReserve(maximum() - coarseBytes);
    }
    mutable std::binary_semaphore entered{0};
    mutable std::binary_semaphore resume{0};

protected:
    bool reclaim(std::size_t) const override {
        if (std::this_thread::get_id() == caller)
            return false;
        entered.release();
        if (!resume.try_acquire_for(std::chrono::seconds(10)))
            return false;
        pinned.reset();
        return true;
    }

private:
    const std::thread::id caller = std::this_thread::get_id();
    mutable std::optional<Reservation> pinned;
};
} // namespace

int main() {
    using namespace beyond_the_stars;
    TriangleSoup floor({{{0, 0, 0}, {8, 4, 0}, {0, 4, 0}}, {{0, 0, 0}, {8, 0, 0}, {8, 4, 0}}});
    const Aabb bounds{{0, 0, -1}, {8, 4, 3}};
    GroundBuildSettings fine;
    fine.cellSize = 0.25F;
    fine.minimumRegionSize = 1;
    fine.maximumGeneratedLinks = 0;
    GroundStreamingSettings settings;
    settings.tileSize = 16;
    settings.tileBorder = 0;
    settings.coarseCellScale = 1;
    settings.asynchronousRefinement = false;
    std::size_t coarseBytes{};
    {
        auto calibration = std::make_shared<RetainedMemoryBudget>(4'000'000);
        GroundNavigationStream oracle(calibration);
        auto coarse = fine;
        coarse.cellSize *= 2;
        if (!require(static_cast<bool>(oracle.synchronize(floor, bounds, coarse, settings)),
                     "coarse budget calibration must build a valid tile"))
            return EXIT_FAILURE;
        coarseBytes = calibration->used();
    }
    auto budget = std::make_shared<GatedBudget>(coarseBytes);
    auto stream = std::make_shared<GroundNavigationStream>(budget);
    settings.coarseCellScale = 2;
    settings.asynchronousRefinement = true;
    const auto update = stream->synchronize(floor, bounds, fine, settings);
    const bool paused = budget->entered.try_acquire_for(std::chrono::seconds(10));
    bool ok = require(update && paused && stream->state().coarseTileCount == 1,
                      "the test must observe a real coarse publication before fine admission");
    engine_detail::ManagedNavigationProvider cache(stream, {}, 8, 1'000'000);
    const Vec3 start{1, 2, 0};
    const Vec3 goal{7, 2, 0};
    const auto coarsePath = cache.findPath(start, goal);
    ok &= require(coarsePath && cache.findPath(start, goal) && cache.cacheStats().hits == 1,
                  "coarse queries must populate a real warm cache");
    budget->resume.release();
    stream->waitForRefinement();
    const auto detailed = stream->state();
    ok &= require(detailed.coarseTileCount == 0 && detailed.pendingRefinementCount == 0
                      && detailed.refinementStatus == GroundStreamingStatus::success
                      && detailed.revision > update.revision,
                  "successful refinement alone must advance the published revision");
    const auto finePath = cache.findPath(start, goal);
    ok &= require(finePath && cache.cacheStats().misses == 2
                      && cache.cacheStats().invalidations == 1 && cache.cacheStats().entries == 1,
                  "fine publication must invalidate the coarse cached corridor without host work");
    if (coarsePath && finePath) {
        ok &= require(!coarsePath.path.topology.empty() && !finePath.path.topology.empty()
                          && coarsePath.path.topology.front().geometry.snapshot
                                 != finePath.path.topology.front().geometry.snapshot,
                      "the fine query must own a different corridor snapshot, not a relabeled hit");
    }
    const auto warm = stream->synchronize(floor, bounds, fine, settings);
    ok &= require(warm && warm.revision == detailed.revision && warm.rebuiltTileCount == 0
                      && cache.findPath(start, goal) && cache.cacheStats().hits == 2,
                  "identical detailed geometry must preserve revision and cache reuse");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
