// Reuse the unchanged historical workload generators, without copying their geometry.
#define main historicalBenchmarkMain
#include "../../../../native/benchmarks/ground_navigation_benchmark.cpp"
#undef main

#include <iomanip>

int main() {
    using namespace beyond_the_stars;
    std::cout << std::setprecision(10) << "[";
    for (const bool stress : {false, true}) {
        GroundBuildSettings settings;
        settings.cellSize = stress ? .1F : .25F;
        settings.cellHeight = .1F;
        settings.agentHeight = 1.8F;
        settings.agentRadius = .35F;
        settings.minimumRegionSize = stress ? 1 : 4;
        settings.mergedRegionSize = stress ? 2 : 12;
        settings.maximumPathPolygons = 8192;
        settings.maximumStraightPathPoints = 4096;
        settings.maximumJumpRise = 1.25F;
        settings.maximumJumpDistance = 2;
        settings.maximumFallDistance = 3;
        settings.maximumGeneratedLinks = 8192;
        settings.maximumRejectedLinkDiagnostics = 0;
        GroundNavigationProvider provider;
        const auto built = provider.build(stress ? makeTraversalStress(16) : makeSlalom(64),
                                          stress ? Aabb{{-1, -1, -1}, {48, 48, 3}}
                                                 : Aabb{{0, 0, -1}, {64, 64, 2}},
                                          settings);
        if (!built) return EXIT_FAILURE;
        const auto debug = provider.debugSnapshot();
        std::size_t outside{}, rounding{}, substantial{};
        float maximumOvershoot{};
        for (const auto& link : debug.links) {
            const auto delta = link.end - link.start;
            const float overshoot = std::hypot(delta.x, delta.y) - settings.maximumJumpDistance;
            maximumOvershoot = std::max(maximumOvershoot, overshoot);
            if (overshoot > 0 || delta.z > settings.maximumJumpRise
                || -delta.z > settings.maximumFallDistance) ++outside;
            if (overshoot > 0 && overshoot <= .0001F) ++rounding;
            if (overshoot > .0001F) ++substantial;
        }
        if (stress) std::cout << ',';
        std::cout << "{\"case\":\"" << (stress ? "platforms" : "slalom")
                  << "\",\"published\":" << debug.links.size()
                  << ",\"outside_limits\":" << outside
                  << ",\"horizontal_overshoot_at_most_0_1mm\":" << rounding
                  << ",\"horizontal_overshoot_above_0_1mm\":" << substantial
                  << ",\"maximum_horizontal_overshoot_m\":" << maximumOvershoot << '}';
    }
    std::cout << "]\n";
}
