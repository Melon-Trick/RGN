#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/path_composer.h>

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
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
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
    ok &= require(combined.topology.size() == 2 && combined.topology[0].snapshot == snapshot
                      && combined.topology[1].snapshot == snapshot
                      && combined.topology[1].firstPathPoint == 1
                      && combined.topology[1].lastPathPoint == 2,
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
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
