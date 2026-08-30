#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

struct PassResult {
    double nanosecondsPerQuery{};
    double checksum{};
};

PassResult runPass(
    const beyond_the_stars::Volume& volume,
    const std::vector<beyond_the_stars::Int3>& samples,
    float maximumDistance) {
    const auto start = Clock::now();
    double checksum{};
    for (const beyond_the_stars::Int3 sample : samples)
        checksum += static_cast<double>(
            volume.clearance(sample, maximumDistance));
    const auto elapsed = std::chrono::duration<double, std::nano>(
        Clock::now() - start).count();
    return {elapsed / static_cast<double>(samples.size()), checksum};
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    constexpr float horizon = 4.0F;
    const auto built = Volume::empty(
        {{0.0F,0.0F,0.0F},{64.0F,64.0F,64.0F}},
        {1.0F, 0.0F, std::uint64_t{64} * 64U * 64U});
    if (!built) {
        std::cerr << "failed to construct benchmark volume\n";
        return EXIT_FAILURE;
    }

    std::vector<Int3> samples;
    for (std::int32_t z = 4; z < 60; z += 2)
        for (std::int32_t y = 4; y < 60; y += 2)
            for (std::int32_t x = 4; x < 60; x += 2)
                samples.push_back({x,y,z});

    built.volume->clearClearanceFieldCache();
    const PassResult cold = runPass(*built.volume, samples, horizon);
    const ClearanceFieldStats afterCold = built.volume->clearanceFieldStats();
    const PassResult warm = runPass(*built.volume, samples, horizon);
    const ClearanceFieldStats afterWarm = built.volume->clearanceFieldStats();

    std::vector<Int3> dynamicVoxels;
    for (std::int32_t z = 28; z <= 36; ++z)
        for (std::int32_t y = 28; y <= 36; ++y)
            for (std::int32_t x = 28; x <= 36; ++x)
                dynamicVoxels.push_back({x,y,z});
    NavigationDynamicOcclusion dynamicObstacle(built.volume);
    const auto updateStart = Clock::now();
    const bool updated = dynamicObstacle.update(dynamicVoxels);
    const double updateMicroseconds = std::chrono::duration<double, std::micro>(
        Clock::now() - updateStart).count();
    const ClearanceFieldStats afterEdit = built.volume->clearanceFieldStats();
    const PassResult incremental = runPass(*built.volume, samples, horizon);
    const ClearanceFieldStats afterIncremental = built.volume->clearanceFieldStats();

    const auto warmHits = afterWarm.hitCount - afterCold.hitCount;
    const auto incrementalHits = afterIncremental.hitCount - afterEdit.hitCount;
    const auto incrementalMisses = afterIncremental.missCount - afterEdit.missCount;
    const auto invalidatedTiles =
        afterEdit.invalidatedTileCount - afterWarm.invalidatedTileCount;
    const auto propagationWorkItems =
        afterEdit.propagationWorkItemCount -
        afterWarm.propagationWorkItemCount;
    const bool valid = cold.checksum == warm.checksum &&
                       warmHits == samples.size() && updated &&
                       invalidatedTiles > 0 &&
                       afterCold.incrementalPropagationEnabled &&
                       afterEdit.propagationUpdateCount >
                           afterWarm.propagationUpdateCount &&
                       afterEdit.cachedTileCount > 0 &&
                       incrementalHits > 0 && incrementalMisses > 0;

    std::cout << std::fixed << std::setprecision(2)
              << "queries=" << samples.size() << '\n'
              << "cold_ns_per_query=" << cold.nanosecondsPerQuery << '\n'
              << "warm_ns_per_query=" << warm.nanosecondsPerQuery << '\n'
              << "incremental_ns_per_query="
              << incremental.nanosecondsPerQuery << '\n'
              << "dynamic_update_us=" << updateMicroseconds << '\n'
              << "warm_speedup="
              << cold.nanosecondsPerQuery / warm.nanosecondsPerQuery << "x\n"
              << "cached_tiles=" << afterIncremental.cachedTileCount << '\n'
              << "cached_samples=" << afterIncremental.cachedSampleCount << '\n'
              << "invalidated_tiles=" << invalidatedTiles << '\n'
              << "propagation_work_items=" << propagationWorkItems << '\n'
              << "incremental_hits=" << incrementalHits << '\n'
              << "incremental_misses=" << incrementalMisses << '\n'
              << "checksum_before=" << warm.checksum << '\n'
              << "checksum_after=" << incremental.checksum << '\n';
    if (!valid)
        std::cerr << "clearance benchmark invariants failed\n";
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
