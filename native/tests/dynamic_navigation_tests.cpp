#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <vector>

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
    const auto built =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 16'384});
    if (!built)
        return EXIT_FAILURE;

    QueryOptions options;
    options.search.maximumExpandedNodes = 50'000;
    NavigationDynamicReplanner replanner;

    Path routed;
    routed.points = {
        {{-3.5F, -2.0F, 0.0F}, built.volume->id()},
        {{-1.0F, -2.0F, 0.0F}, built.volume->id()},
        {{1.0F, -2.0F, 0.0F}, built.volume->id()},
        {{3.0F, -2.0F, 0.0F}, built.volume->id()},
        {{3.0F, 2.0F, 0.0F}, built.volume->id()},
    };
    routed.volumeRevision = built.volume->revision();
    const auto unchanged = replanner.repair(*built.volume,
                                            routed,
                                            routed.points.front().position,
                                            routed.points.back().position,
                                            options);
    ok &= require(unchanged && unchanged.level == NavigationReplanLevel::localAvoidance,
                  "an unobstructed route must stay at the local-avoidance level");

    Path semantic = routed;
    semantic.discontinuities = {{17, 27, 1, 2}};
    const auto refused = replanner.repair(*built.volume,
                                          semantic,
                                          semantic.points.front().position,
                                          semantic.points.back().position,
                                          options);
    ok &= require(!refused && refused.query.status == PathStatus::invalidRequest
                      && refused.validatedSegments == 0 && refused.searchedNodes == 0,
                  "single-volume repair must not discard provider-local action semantics");
    ok &= require(!NavigationPathPostProcessor::process(semantic, *built.volume, options)
                      && semantic.points.size() == routed.points.size()
                      && semantic.points[1].position == routed.points[1].position
                      && semantic.discontinuities.front().entryPathPoint == 1
                      && semantic.discontinuities.front().exitPathPoint == 2,
                  "volume optimization must reject semantic routes without mutating their indices");

    NavigationDynamicOcclusion movingWall(built.volume);
    std::vector<Int3> wall;
    for (int z = 6; z <= 9; ++z)
        for (int y = 2; y <= 6; ++y)
            for (int x = 7; x <= 8; ++x)
                wall.push_back({x, y, z});
    ok &= require(movingWall.update(wall), "moving wall must update the SVO transactionally");
    const auto partiallyRepaired = replanner.repair(*built.volume,
                                                    routed,
                                                    routed.points.front().position,
                                                    routed.points.back().position,
                                                    options);
    ok &=
        require(partiallyRepaired && partiallyRepaired.level == NavigationReplanLevel::partialReplan
                    && partiallyRepaired.rejoinPointIndex > 0
                    && partiallyRepaired.repairCandidatesEvaluated == 1
                    && partiallyRepaired.validatedSegments <= routed.points.size()
                    && partiallyRepaired.reusedPathPoints > 0 && partiallyRepaired.searchedNodes > 0
                    && !partiallyRepaired.query.path.corridor.empty()
                    && partiallyRepaired.query.path.volumeRevision == built.volume->revision(),
                "a local obstruction must reconnect once to a prevalidated path suffix");
    for (std::size_t index = 1; index < partiallyRepaired.query.path.points.size(); ++index) {
        const bool clear = NavigationRaycaster::lineOfSight(
            *built.volume,
            partiallyRepaired.query.path.points[index - 1].position,
            partiallyRepaired.query.path.points[index].position);
        if (!clear) {
            const Vec3 from = partiallyRepaired.query.path.points[index - 1].position;
            const Vec3 to = partiallyRepaired.query.path.points[index].position;
            std::cerr << "blocked repaired segment " << index - 1 << " -> " << index << ": ("
                      << from.x << ',' << from.y << ',' << from.z << ") to (" << to.x << ',' << to.y
                      << ',' << to.z << ")\n";
        }
        ok &= require(clear, "every partially repaired segment must remain collision-free");
    }

    ok &= require(movingWall.clear(), "temporary moving wall must clear transactionally");
    const auto recovered = replanner.repair(*built.volume,
                                            routed,
                                            routed.points.front().position,
                                            routed.points.back().position,
                                            options);
    ok &= require(recovered && recovered.level == NavigationReplanLevel::localAvoidance,
                  "clearing a temporary crowd/obstacle must avoid unnecessary replanning");

    Path direct;
    direct.points = {{{-3.5F, 0.0F, 0.0F}, built.volume->id()},
                     {{3.5F, 0.0F, 0.0F}, built.volume->id()}};
    built.volume->setOccupied({{-0.5F, -1.0F, -1.0F}, {0.5F, 1.0F, 1.0F}}, true);
    const auto full = replanner.repair(*built.volume,
                                       direct,
                                       direct.points.front().position,
                                       direct.points.back().position,
                                       options);
    ok &= require(full && full.level == NavigationReplanLevel::fullReplan && full.searchedNodes > 0
                      && full.query.path.points.size() >= 3,
                  "a closed door on a two-point route must trigger a complete detour");

    built.volume->setOccupied({{-0.5F, -4.0F, -4.0F}, {0.5F, 4.0F, 4.0F}}, true);
    const auto blocked = replanner.repair(*built.volume,
                                          direct,
                                          direct.points.front().position,
                                          direct.points.back().position,
                                          options);
    ok &= require(!blocked && blocked.level == NavigationReplanLevel::failed
                      && blocked.query.status == PathStatus::noPath,
                  "a permanently blocked corridor must report failure without a stale path");

    NavigationReplanSettings invalid;
    invalid.maximumRepairCandidates = 0;
    ok &= require(replanner.repair(*built.volume, direct, {}, {}, options, invalid).query.status
                      == PathStatus::invalidRequest,
                  "dynamic replan budgets must be explicit and non-zero");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
