#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/path_composer.h>

#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool exactJunctions() {
    using namespace beyond_the_stars;
    bool ok = true;
    for (const Vec3 offset : {Vec3{}, Vec3{100, -200, 10}}) {
        for (const Vec3 delta :
             {Vec3{0.00005F, 0, 0}, Vec3{0, -0.00005F, 0}, Vec3{0, 0, 0.00005F}}) {
            const Vec3 landing = offset + Vec3{1, 0, 0};
            const Vec3 next = landing + delta;
            Path first;
            first.points = {{offset}, {landing}};
            first.discontinuities = {{17, 27, 0, 1}};
            Path second;
            second.points = {{next}, {offset + Vec3{2, 0, 0}}};
            second.discontinuities = {{18, 28, 0, 1}};
            Path combined = first;
            const auto range = detail::PathComposer::appendSegment(combined, second);
            ok &= require(range && combined.points.size() == 4
                              && combined.points[1].position == landing
                              && combined.points[2].position == next
                              && combined.discontinuities[0].exitPathPoint == 1
                              && combined.discontinuities[1].entryPathPoint == 2,
                          "nearby segment endpoints must not move an action's landing or takeoff");
            combined = first;
            const auto index = detail::PathComposer::appendConnector(combined, {next});
            ok &= require(index == 2 && combined.points.size() == 3
                              && combined.points[index].position == next
                              && combined.points[1].position == landing,
                          "an explicit connector must preserve its exact requested endpoint");
            const auto repeated = detail::PathComposer::appendConnector(combined, {next});
            ok &= require(repeated == index && combined.points.size() == 3,
                          "exactly identical connectors must still share a point");
        }
    }
    return ok;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = exactJunctions();
    auto snapshot = std::make_shared<NavigationCorridorSnapshot>();
    snapshot->domain = navigation_domains::ground;
    snapshot->source = 1;
    snapshot->vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    snapshot->triangles = {{{0, 1, 2}}};
    snapshot->cells = {{7, 0, 3, 3, 0, 1, false}};
    ok &= require(snapshot->valid(), "a complete corridor surface must be valid");
    auto broken = *snapshot;
    broken.triangles.front()[2] = 3;
    ok &= require(!broken.valid(), "triangles may not reference another cell or missing vertices");
    broken = *snapshot;
    broken.cells.front().firstVertex = std::numeric_limits<std::size_t>::max();
    ok &= require(!broken.valid(), "malformed offsets must fail without arithmetic overflow");
    broken = *snapshot;
    broken.cells.front().transition = true;
    ok &= require(!broken.valid(), "walkable triangles must not be mislabeled as jump cells");
    broken = *snapshot;
    broken.triangles.push_back({0, 1, 2});
    ok &= require(!broken.valid(), "unowned detail triangles must not invent corridor support");

    Path first;
    first.points = {{{0, 0, 0}}, {{1, 0, 0}}};
    first.corridor = {{{0, 0, 0}, {}, 0.4F}, {{1, 0, 0}, {}, 0.3F}};
    first.topology = {{0, 1, snapshot}};
    Path second;
    second.points = {{{1, 0, 0}}, {{2, 0, 0}}};
    second.corridor = {{{1, 0, 0}, {}, 0.2F}, {{2, 0, 0}, {}, 0.5F}};
    second.topology = {{0, 1, snapshot}};
    Path combined;
    static_cast<void>(detail::PathComposer::appendSegment(combined, first));
    static_cast<void>(detail::PathComposer::appendSegment(combined, second));
    ok &= require(combined.points.size() == 3 && combined.corridor.size() == 3
                      && combined.corridor[1].availableRadius == 0.2F,
                  "distinct Ground samples with null voxel IDs must survive composition");
    ok &= require(
        combined.topology.size() == 2 && combined.topology[0].geometry.snapshot == snapshot
            && combined.topology[1].geometry.snapshot == snapshot
            && combined.topology[1].firstPathPoint == 1 && combined.topology[1].lastPathPoint == 2,
        "shared endpoints must rebase topology spans without copying snapshot buffers");
    combined.volumeRevision = 12;
    combined.cost = 42;
    combined.expandedNodes = 9;
    const auto sliced = extractPathRange(combined, 1, 2);
    ok &= require(
        sliced.points.size() == 2 && sliced.corridor.size() == 2
            && sliced.corridor.front().availableRadius == 0.2F && sliced.topology.size() == 1
            && sliced.topology.front().firstPathPoint == 0
            && sliced.topology.front().lastPathPoint == 1 && sliced.volumeRevision == 12
            && sliced.cost == 42 && sliced.expandedNodes == 9,
        "execution slicing must preserve provenance and drop neighboring endpoint-only spans");
    ok &= require(extractPathRange(combined, 2, 1).empty()
                      && extractPathRange(combined, 0, combined.points.size()).empty(),
                  "execution slices must reject reversed and out-of-range intervals");
    const auto before = pathDynamicStorageBytes(combined);
    combined.topology.clear();
    ok &= require(before - pathDynamicStorageBytes(combined) == snapshot->storageBytes() * 2,
                  "cache memory accounting must conservatively charge each retained snapshot");

    Path linked;
    linked.points = {{{1, 0, 0}}, {{2, 0, 0}}, {{3, 0, 1}}, {{4, 0, 1}}};
    linked.discontinuities = {{17, 27, 1, 2}};
    Path composed = first;
    static_cast<void>(detail::PathComposer::appendSegment(composed, linked));
    ok &= require(validPathDiscontinuities(composed) && composed.discontinuities.size() == 1
                      && composed.discontinuities.front().source == 17
                      && composed.discontinuities.front().reference == 27
                      && composed.discontinuities.front().entryPathPoint == 2
                      && composed.discontinuities.front().exitPathPoint == 3,
                  "composition must preserve link identity and rebase explicit endpoint indices");
    const auto linkSlice = extractPathRange(composed, 2, 3);
    ok &= require(linkSlice.discontinuities.size() == 1
                      && linkSlice.discontinuities.front().entryPathPoint == 0
                      && linkSlice.discontinuities.front().exitPathPoint == 1
                      && extractPathRange(composed, 0, 2).discontinuities.empty()
                      && extractPathRange(composed, 3, 4).discontinuities.empty(),
                  "slicing must retain the complete action, not re-execute it on adjacent floors");
    ok &= require(MotionPlan::buildGround(linkSlice, 0.3F, 1.8F).status()
                      == MotionPlanStatus::requiresActionSplit,
                  "explicit links must never be treated as ordinary walkable points");
    linked.discontinuities.front().exitPathPoint = std::numeric_limits<std::size_t>::max();
    const auto unchangedSize = composed.points.size();
    static_cast<void>(detail::PathComposer::appendSegment(composed, linked));
    ok &= require(composed.points.size() == unchangedSize && extractPathRange(linked, 0, 1).empty()
                      && MotionPlan::buildGround(linked, 0.3F, 1.8F).status()
                             == MotionPlanStatus::invalid,
                  "malformed action ranges must reject composition/extraction/fitting atomically");
    linked.discontinuities = {{17, 27, 1, 2}, {17, 28, 1, 2}};
    ok &= require(!validPathDiscontinuities(linked),
                  "overlapping or unordered action occurrences must be rejected");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
