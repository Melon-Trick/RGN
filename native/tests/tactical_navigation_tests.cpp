#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    const auto first =
        Volume::empty({{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}, {1.0F, 0.0F, 1024});
    const auto second =
        Volume::empty({{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}, {1.0F, 0.0F, 1024});
    if (!first || !second)
        return EXIT_FAILURE;
    first.volume->setOccupied({{-2.1F, -0.6F, -2.0F}, {-1.9F, 0.6F, 2.0F}}, true);

    TacticalReasoning tactical;
    NavigationTacticalDataConverter converter;
    const auto tacticalData = converter.build(*first.volume, {1024, 128, 10'000, true});
    ok &= require(static_cast<bool>(tacticalData), "tactical region build must succeed");
    ok &= require(!tacticalData.data.regions.empty(), "tactical build must create regions");
    TacticalQuery query;
    query.origin = {-3.5F, 0.0F, 0.0F};
    query.observers = {{-0.5F, 0.0F, 0.0F}};
    const auto candidates = tactical.findBest(*first.volume, tacticalData.data, query);
    ok &= require(!candidates.empty(), "tactical query must rank candidates");
    query.observers.push_back({std::numeric_limits<float>::quiet_NaN(), 0.0F, 0.0F});
    ok &= require(tactical.findBest(*first.volume, tacticalData.data, query).empty(),
                  "invalid tactical observers must be rejected");

    QueryOptions navOptions;
    navOptions.search.maximumExpandedNodes = 10'000;
    VolumeRegistry navigation;
    ok &=
        require(navigation.registerVolume(first.volume) && navigation.registerVolume(second.volume),
                "multi-volume registry must accept unique volumes");
    const auto path =
        navigation.findPath({-3.5F, 1.5F, 1.5F}, {3.5F, 1.5F, 1.5F}, navOptions, 0.01F);
    ok &= require(path.status == PathStatus::success,
                  "adjacent volumes must produce one combined path");
    ok &= require(path.path.points.front().volume == first.volume->id()
                      && path.path.points.back().volume == second.volume->id(),
                  "combined path must preserve volume identity");
    ok &= require(navigation
                          .findPath({-3.5F, 1.5F, 1.5F},
                                    {3.5F, 1.5F, 1.5F},
                                    navOptions,
                                    std::numeric_limits<float>::quiet_NaN())
                          .status
                      == PathStatus::invalidRequest,
                  "non-finite volume gaps must be rejected");
    ok &= require(navigation.volume(first.volume->id()) == first.volume,
                  "portable world subsystem must own and resolve registered volumes");
    ok &= require(path.status == PathStatus::success && navigation.volumeIds().size() == 2,
                  "portable world subsystem must coordinate cross-volume queries");
    ok &= require(navigation.unregisterVolume(second.volume->id())
                      && navigation.volume(second.volume->id()) == nullptr,
                  "portable world subsystem must unload volumes without stale identity entries");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
