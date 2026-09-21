#include <utility>
#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <memory>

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
    NavigationSemanticLayer semantics;

    NavAreaMetadata danger;
    danger.semantic = NavSemantic::danger;
    danger.traversalCostMultiplier = 20.0F;
    danger.priority = 10;
    const Aabb central{{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}};
    const auto dangerId = semantics.addArea(central, danger);
    ok &= require(dangerId.has_value() && semantics.revision() == 2,
                  "semantic areas must receive stable IDs and advance their revision");

    NavAreaMetadata road;
    road.semantic = NavSemantic::road;
    road.priority = 20;
    road.userData = 77;
    const auto roadId = semantics.addArea({{-0.5F, -0.5F, -0.5F}, {0.5F, 0.5F, 0.5F}}, road);
    const auto overlap = semantics.resolve({0.0F, 0.0F, 0.0F});
    ok &= require(roadId && overlap && overlap->id == *roadId
                      && overlap->metadata.semantic == NavSemantic::road,
                  "overlapping semantic areas must resolve by deterministic priority");
    ok &= require(roadId && semantics.removeArea(*roadId),
                  "the overlap fixture must be removable before route-cost validation");

    const auto built =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
    if (!built)
        return EXIT_FAILURE;
    auto policy = std::make_shared<NavigationSemanticPolicy>(semantics);
    QueryOptions weighted;
    weighted.search.algorithm = SearchAlgorithm::aStar;
    weighted.search.connectivity = 6;
    weighted.search.maximumExpandedNodes = 20'000;
    weighted.policies.queryFilter = policy;
    weighted.policies.traversalCostCalculator = policy;
    weighted.postProcessing.shortcutPath = true;
    weighted.postProcessing.smoothingSubdivisions = 4;
    const auto detour = NavigationPlanner::findPath(
        *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, weighted);
    ok &= require(detour.status == PathStatus::success && detour.path.points.size() > 2,
                  "high semantic traversal costs must produce a deliberate detour");
    ok &=
        require(detour.path.postProcess.shortcutAttempts > 0
                    && !detour.path.postProcess.revertedToRawPath && !detour.path.corridor.empty()
                    && NavigationPathPostProcessor::validate(detour.path, *built.volume, weighted),
                "semantic-aware post-processing must remain active and validated");
    for (const PathPoint& point : detour.path.points)
        ok &= require(!central.contains(point.position),
                      "semantic-aware post-processing must not shortcut through costly areas");
    for (const NavigationPathCorridorSample& sample : detour.path.corridor)
        ok &= require(!central.contains(sample.center),
                      "the complete corridor must avoid costly semantic space");

    QueryOptions shared = weighted;
    shared.policies.queryFilter.reset();
    shared.policies.traversalCostCalculator.reset();
    shared.customPolicy(std::make_shared<NavigationSemanticPolicy>(semantics.snapshot()));
    Vec3 from{-3.5F, 0.5F, 0.5F}, to{3.5F, 0.5F, 0.5F};
    for (int direction = 0; direction < 2; ++direction) {
        const auto legacy = NavigationPlanner::findPath(*built.volume, from, to, weighted);
        const auto unified = NavigationPlanner::findPath(*built.volume, from, to, shared);
        ok &= require(legacy && unified && legacy.path.cost == unified.path.cost
                          && legacy.path.points.size() == unified.path.points.size(),
                      "shared semantic policy must preserve legacy detour and cost");
        if (legacy.path.points.size() == unified.path.points.size())
            for (std::size_t i = 0; i < legacy.path.points.size(); ++i)
                ok &= require(legacy.path.points[i].position == unified.path.points[i].position,
                              "shared semantic post-processing must preserve every legacy point");
        std::swap(from, to);
    }

    NavAreaMetadata restricted;
    restricted.semantic = NavSemantic::restricted;
    restricted.blocked = true;
    restricted.priority = 30;
    const auto restrictedId =
        semantics.addArea({{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}}, restricted);
    const auto restrictedPath = NavigationPlanner::findPath(
        *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, weighted);
    ok &= require(restrictedId && restrictedPath.status == PathStatus::success,
                  "restricted regions must be avoidable when free space exists around them");
    for (const PathPoint& point : restrictedPath.path.points)
        ok &= require(!central.contains(point.position),
                      "blocked semantic regions must reject voxel expansion");

    NavAreaMetadata door;
    door.semantic = NavSemantic::door;
    door.action = NavAction::fromName("test.open-door");
    door.priority = 40;
    door.userData = 1234;
    const auto doorId = semantics.addArea({{2.5F, 1.5F, -0.5F}, {3.5F, 2.5F, 0.5F}}, door);
    Path annotated;
    annotated.points = {{{0.0F, 2.0F, 0.0F}}, {{3.0F, 2.0F, 0.0F}}};
    const auto annotations = semantics.annotate(annotated);
    ok &= require(doorId && annotations.size() == 1 && annotations.front().pathPointIndex == 1
                      && annotations.front().area.metadata.action
                             == NavAction::fromName("test.open-door")
                      && annotations.front().area.metadata.userData == 1234,
                  "semantic path annotations must preserve actions and caller metadata");

    NavAreaMetadata invalid;
    invalid.traversalCostMultiplier = 0.5F;
    ok &= require(!semantics.addArea(central, invalid) && semantics.removeArea(*dangerId)
                      && !semantics.area(*dangerId),
                  "invalid costs must be rejected and semantic areas removable by stable ID");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
