#include <rgn/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool retainedSuffixContracts(const rgn::Volume& volume) {
    using namespace rgn;
    const std::array<Vec3, 3> axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    bool ok = true;
    for (const auto axis : axes) {
        for (const float sign : {-1.F, 1.F}) {
            for (const float radius : {0.F, 0.125F}) {
                for (const bool shortcut : {false, true}) {
                    QueryOptions options;
                    options.traversal.agentRadius = radius;
                    options.postProcessing.shortcutPath = shortcut;
                    for (const bool singleton : {false, true}) {
                        Path original;
                        if (!singleton)
                            original.points.push_back({axis * (-3.F * sign), volume.id()});
                        const Vec3 goal = axis * (3.F * sign);
                        original.points.push_back({goal, volume.id()});
                        for (const float fraction : {0.5F, 0.75F, 1.F}) {
                            const Vec3 current = goal * fraction;
                            const auto repaired = NavigationDynamicReplanner{}.repair(
                                volume, original, current, goal, options);
                            ok &= require(
                                repaired && repaired.level == NavigationReplanLevel::localAvoidance
                                    && repaired.searchedNodes == 0 && !repaired.query.path.empty()
                                    && repaired.query.path.points.front().position == current
                                    && repaired.query.path.points.back().position == goal
                                    && NavigationPathPostProcessor::validate(
                                        repaired.query.path, volume, options),
                                "local refresh must retain a pending terminal waypoint on every "
                                "axis");
                            ok &= require(original.points.back().position == goal
                                              && original.points.size() == (singleton ? 1U : 2U),
                                          "refresh must not mutate the published source route");
                        }
                    }
                }
            }
        }
    }
    return ok;
}

bool retainedJoinContracts() {
    using namespace rgn;
    const std::array<Vec3, 3> axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    bool ok = true;
    for (std::size_t plane = 0; plane < axes.size(); ++plane) {
        for (const float sign : {-1.F, 1.F}) {
            const auto point = [&](float x, float y, float z) {
                return axes[plane] * (sign * x) + axes[(plane + 1) % axes.size()] * y
                       + axes[(plane + 2) % axes.size()] * z;
            };
            const auto world = Volume::empty({{-6, -6, -6}, {6, 6, 6}}, {0.5F});
            if (!world)
                return false;
            const Vec3 first = point(-1.5F, 1.F, -0.5F);
            const Vec3 last = point(0.F, 2.5F, 0.5F);
            world.volume->setOccupied(
                {{std::min(first.x, last.x), std::min(first.y, last.y), std::min(first.z, last.z)},
                 {std::max(first.x, last.x), std::max(first.y, last.y), std::max(first.z, last.z)}},
                true);
            Path path;
            // Use voxel centres with clearance on both sides of the corner. A
            // boundary-aligned zero-width route would not prove reuse for a body.
            path.points = {{point(-5.25F, 0.25F, 0.25F), world.volume->id()},
                           {point(1.25F, 0.25F, 0.25F), world.volume->id()},
                           {point(1.25F, 3.25F, 0.25F), world.volume->id()}};
            const Vec3 current = point(-1.25F, 0.25F, 0.25F);
            const Vec3 goal = path.points.back().position;
            for (const float radius : {0.F, 0.125F}) {
                for (const bool shortcut : {false, true}) {
                    QueryOptions options;
                    options.traversal.agentRadius = radius;
                    options.postProcessing.shortcutPath = shortcut;
                    ok &= require(
                        NavigationPathPostProcessor::evaluateSegment(
                            *world.volume, current, path.points[1].position, options)
                                .valid
                            && NavigationPathPostProcessor::validate(path, *world.volume, options),
                        "corner fixture must have a valid connection and suffix for the configured "
                        "body");
                    ok &= require(!NavigationPathPostProcessor::evaluateSegment(
                                       *world.volume, current, goal, options)
                                       .valid,
                                  "corner fixture must forbid dropping the certified join point");
                    const auto repaired = NavigationDynamicReplanner{}.repair(
                        *world.volume, path, current, goal, options);
                    if (!repaired || repaired.level != NavigationReplanLevel::localAvoidance) {
                        std::cerr << "join diagnostic plane=" << plane << " sign=" << sign
                                  << " radius=" << radius << " shortcut=" << shortcut
                                  << " connection="
                                  << NavigationPathPostProcessor::evaluateSegment(
                                         *world.volume, current, path.points[1].position, options)
                                         .valid
                                  << " suffix="
                                  << NavigationPathPostProcessor::validate(
                                         path, *world.volume, options)
                                  << " reason=" << repaired.query.message << '\n';
                    }
                    ok &= require(
                        repaired && repaired.level == NavigationReplanLevel::localAvoidance
                            && repaired.searchedNodes == 0 && !repaired.query.path.empty()
                            && repaired.query.path.points.front().position == current
                            && repaired.query.path.points.back().position == goal
                            && NavigationPathPostProcessor::validate(
                                repaired.query.path, *world.volume, options),
                        "local refresh must retain the validated connection through a corner");
                }
            }
        }
    }
    return ok;
}

bool continuationProgressContracts(const rgn::Volume& volume) {
    using namespace rgn;
    const std::array<Vec3, 3> axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    bool ok = true;
    for (const auto axis : axes)
        for (const float sign : {-1.F, 1.F})
            for (const float radius : {0.F, 0.125F})
                for (const bool shortcut : {false, true}) {
                    QueryOptions options;
                    options.traversal.agentRadius = radius;
                    options.postProcessing.shortcutPath = shortcut;
                    const Vec3 start = axis * (-3.F * sign);
                    const Vec3 goal = axis * (3.F * sign);
                    Path path;
                    path.points = {{start, volume.id()}, {goal, volume.id()}};
                    for (const float fraction : {0.125F, 0.25F, 0.5F, 0.75F, 1.F}) {
                        const Vec3 current = start + (goal - start) * fraction;
                        const auto repaired = NavigationDynamicReplanner{}.repair(
                            volume, path, current, goal, options);
                        ok &= require(
                            repaired && repaired.level == NavigationReplanLevel::localAvoidance
                                && repaired.query.path.points.size() == (current == goal ? 1U : 2U)
                                && repaired.query.path.points.front().position == current
                                && repaired.query.path.points.back().position == goal
                                && repaired.searchedNodes == 0,
                            "continuation must consume a vertex behind the observed segment "
                            "progress");
                    }
                }
    return ok;
}

bool continuationGeometryContracts(const rgn::Volume& volume) {
    using namespace rgn;
    const std::array<Vec3, 3> axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    bool ok = true;
    for (std::size_t plane = 0; plane < axes.size(); ++plane)
        for (const float sign : {-1.F, 1.F})
            for (const float radius : {0.F, 0.125F})
                for (const unsigned smoothing : {0U, 1U}) {
                    const auto point = [&](float x, float y) {
                        return axes[plane] * (sign * x) + axes[(plane + 1) % axes.size()] * y;
                    };
                    Path path;
                    path.points = {{point(-3, -1), volume.id()},
                                   {point(1, -1), volume.id()},
                                   {point(1, 3), volume.id()}};
                    QueryOptions options;
                    options.traversal.agentRadius = radius;
                    options.postProcessing.shortcutPath = true;
                    options.postProcessing.smoothingSubdivisions = smoothing;
                    const auto repaired =
                        NavigationDynamicReplanner{}.repair(volume,
                                                            path,
                                                            path.points.front().position,
                                                            path.points.back().position,
                                                            options);
                    bool same = repaired && repaired.query.path.points.size() == path.points.size();
                    if (same)
                        for (std::size_t i = 0; i < path.points.size(); ++i)
                            same &=
                                repaired.query.path.points[i].position == path.points[i].position;
                    ok &= require(
                        same && repaired.level == NavigationReplanLevel::localAvoidance
                            && repaired.query.path.postProcess.acceptedShortcuts == 0
                            && repaired.searchedNodes == 0
                            && NavigationPathPostProcessor::validate(
                                repaired.query.path, volume, options),
                        "continuation revalidates accepted geometry without optimizing it again");
                }
    return ok;
}
} // namespace

int main() {
    using namespace rgn;
    bool ok = true;
    const auto built =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 16'384});
    if (!built)
        return EXIT_FAILURE;
    ok &= retainedSuffixContracts(*built.volume);
    ok &= retainedJoinContracts();
    ok &= continuationProgressContracts(*built.volume);
    ok &= continuationGeometryContracts(*built.volume);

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
