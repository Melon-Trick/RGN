#include <rgn/navigation/ground/build/ground_builder.h>
#include <rgn/navigation/ground/ground_corridor_capture.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/query/ground_query_allocation.h>
#include <rgn/navigation/ground/query/ground_query_mesh.h>
#include <rgn/navigation/ground/query/ground_query_mesh_builder.h>
#include <rgn/navigation/ground/query/ground_query_status.h>
#include <rgn/navigation/ground/traversal/ground_traversal_link_builder.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>

#include "ground_path_support.h"

namespace {
using namespace rgn;

std::uint64_t fingerprint(const ground::TraversalLinkBuffer& links) {
    std::uint64_t hash = 14695981039346656037ULL;
    const auto add = [&](std::uint64_t value) { hash = (hash ^ value) * 1099511628211ULL; };
    for (float value : links.vertices)
        add(std::bit_cast<std::uint32_t>(value));
    for (float value : links.radii)
        add(std::bit_cast<std::uint32_t>(value));
    for (auto value : links.flags)
        add(value);
    for (auto value : links.areas)
        add(value);
    for (auto value : links.directions)
        add(value);
    for (auto value : links.identifiers)
        add(value);
    return hash;
}

bool scenario(int scene) {
    rgnGroundBuildContext context;
    rgnGroundBuildHeightfield field;
    constexpr std::array<float, 3> minimum{0, 0, 0};
    constexpr std::array<float, 3> maximum{6, 6, 6};
    constexpr float cellSize = 0.5F;
    constexpr float cellHeight = 0.2F;
    if (!rgnGroundBuildCreateHeightfield(
            &context, field, 12, 12, minimum.data(), maximum.data(), cellSize, cellHeight))
        return false;
    for (int z = 0; z < 12; ++z) {
        for (int x = 0; x < 12; ++x) {
            if (scene == 2 && (x == 5 || x == 6))
                continue;
            const unsigned short top =
                static_cast<unsigned short>(scene == 1 || scene == 4 ? (x < 6 ? 5 : 10)
                                            : scene == 3             ? 5 + (x / 3) * 2
                                                                     : 5);
            if (!rgnGroundBuildAddSpan(
                    &context, field, x, z, 0, top, RGN_GROUND_BUILD_WALKABLE_AREA, 0))
                return false;
            if (scene == 4 && x < 6 && !rgnGroundBuildAddSpan(&context, field, x, z, 12, 14, 0, 0))
                return false;
        }
    }
    rgnGroundBuildConfig config{};
    config.cs = cellSize;
    config.ch = cellHeight;
    config.walkableHeight = 9;
    config.walkableClimb = 2;
    GroundBuildSettings settings;
    settings.agentHeight = 1.8F;
    settings.agentRadius = 0.2F;
    settings.maximumClimb = 0.4F;
    settings.maximumJumpRise = 1.2F;
    settings.maximumJumpDistance = 3.0F;
    settings.maximumFallDistance = 3.0F;
    bool ok = true;
    // Small non-power-of-two limits exercise reservoir replacement and capped growth.
    for (std::size_t limit : std::array<std::size_t, 5>{0, 1, 3, 17, 65536}) {
        const auto links = ground::generateTraversalLinks(field, config, settings, limit);
        const auto repeated = ground::generateTraversalLinks(field, config, settings, limit);
        ok &= links.size() <= limit && links.vertices.size() == links.size() * 6
              && links.flags.size() == links.size() && links.areas.size() == links.size()
              && links.directions.size() == links.size() && links.identifiers.size() == links.size()
              && fingerprint(links) == fingerprint(repeated);
        if (scene == 0)
            ok &= links.size() == 0;
        if ((scene == 1 || scene == 2) && limit > 0)
            ok &= links.size() > 0;
        // Geometric growth may retain spare slots, but never the whole configured maximum
        // for an empty or sparse result. Check all six aligned arrays, not only vertices.
        const auto capacityLimit = std::min(limit, links.size() * 2);
        ok &= links.vertices.capacity() <= capacityLimit * 6
              && links.radii.capacity() <= capacityLimit && links.flags.capacity() <= capacityLimit
              && links.areas.capacity() <= capacityLimit
              && links.directions.capacity() <= capacityLimit
              && links.identifiers.capacity() <= capacityLimit;
        std::cout << "scene=" << scene << " limit=" << limit << " count=" << links.size()
                  << " fingerprint=" << fingerprint(links) << '\n';
    }
    return ok;
}

struct AttachmentCase {
    float scale;
    float offset;
    bool rotated;
    int sample;
};

bool createAttachmentMesh(rgnGroundQueryNavMesh& mesh, AttachmentCase test) {
    // Two disconnected triangles; projection onto the slanted edge may round outside it.
    // This isolates the same attachment error as the retained Recast action endpoints.
    unsigned short vertices[]{0, 0, 0, 0, 0, 32, 32, 0, 0, 48, 0, 0, 48, 0, 23, 80, 0, 0};
    if (test.rotated)
        for (std::size_t i = 0; i < 6; ++i)
            std::swap(vertices[3 * i], vertices[3 * i + 2]);
    constexpr unsigned short null = 0xffff;
    const unsigned short polygons[]{0, 1, 2, null, null, null, 3, 4, 5, null, null, null};
    const unsigned short flags[]{1, 1};
    const unsigned char areas[]{0, 0};
    const float cs = .3F * test.scale;
    const float along = static_cast<float>(test.sample) / 4.F;
    float endpoints[]{test.offset + 4 * cs,
                      0,
                      test.offset + 4 * cs,
                      test.offset + (48 + along) * cs,
                      0,
                      test.offset + (23 - along * 23.F / 32.F) * cs + .5F * cs};
    if (test.rotated) {
        std::swap(endpoints[0], endpoints[2]);
        std::swap(endpoints[3], endpoints[5]);
    }
    const float radius[]{.6F * test.scale};
    const unsigned short linkFlags[]{1};
    const unsigned char linkAreas[]{0}, directions[]{1};
    const unsigned int identifiers[]{37};
    rgnGroundQueryNavMeshCreateParams p{};
    p.verts = vertices;
    p.vertCount = 6;
    p.polys = polygons;
    p.polyFlags = flags;
    p.polyAreas = areas;
    p.polyCount = 2;
    p.nvp = 3;
    p.bmin[0] = p.bmin[2] = test.offset;
    p.bmax[0] = p.bmax[2] = test.offset + 32 * test.scale;
    p.bmax[1] = 2 * test.scale;
    p.cs = cs;
    p.ch = .2F * test.scale;
    p.walkableHeight = 2 * test.scale;
    p.walkableRadius = .25F * test.scale;
    p.walkableClimb = .9F * test.scale;
    p.offMeshConVerts = endpoints;
    p.offMeshConRad = radius;
    p.offMeshConFlags = linkFlags;
    p.offMeshConAreas = linkAreas;
    p.offMeshConDir = directions;
    p.offMeshConUserID = identifiers;
    p.offMeshConCount = 1;
    p.buildBvTree = true;
    unsigned char* data{};
    int size{};
    if (rgnGroundQueryCreateNavMeshData(&p, &data, &size) != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
        return false;
    if (rgnGroundQueryStatusSucceed(mesh.init(data, size, RGN_GROUND_QUERY_TILE_FREE_DATA)))
        return true;
    rgnGroundQueryFree(data);
    return false;
}

bool attachedEndpoints(AttachmentCase test) {
    rgnGroundQueryNavMesh mesh;
    if (!createAttachmentMesh(mesh, test))
        return false;
    const rgnGroundQueryNavMesh& immutable = mesh;
    const auto* tile = immutable.getTile(0);
    const auto base = mesh.getPolyRefBase(tile);
    unsigned attached{};
    for (auto i = tile->polys[2].firstLink; i != RGN_GROUND_QUERY_NULL_LINK;
         i = tile->links[i].next)
        if (tile->links[i].ref && tile->links[i].edge < 2)
            ++attached;
    if (attached != 2) {
        std::cerr << "both fixture endpoints must attach\n";
        return false;
    }
    const std::array references{base, base | rgnGroundQueryPolyRef{1}};
    auto surface = ground::detail::captureCorridor(mesh, 1, .2F * test.scale, references);
    if (!surface)
        return false;
    bool ok = true;
    for (bool reverse : {false, true}) {
        float from[3]{}, to[3]{};
        if (rgnGroundQueryStatusFailed(mesh.getOffMeshConnectionPolyEndPoints(
                base | (reverse ? 1U : 0U), base | 2U, from, to)))
            return false;
        Path path;
        path.points = {{{from[0], from[2], from[1]}}, {{to[0], to[2], to[1]}}};
        path.topology = {{0, 1, surface}};
        if (ground_test::unsupportedPathPoints(path) != 0) {
            std::cerr << "attached action endpoints must lie on their captured surface\n";
            ok = false;
        }
    }
    return ok;
}

bool attachmentContract() {
    bool ok = true;
    for (float scale : {.5F, 1.F, 2.F})
        for (float offset : {0.F, 5000.F, -5000.F})
            for (bool rotated : {false, true})
                for (int sample = 1; sample <= 64; ++sample)
                    ok &= attachedEndpoints({scale, offset, rotated, sample});
    std::cout << "attachment_endpoint_checks=2304\n";
    return ok;
}
} // namespace

int main() {
    bool ok = true;
    ok &= attachmentContract();
    for (int scene = 0; scene < 5; ++scene)
        ok &= scenario(scene);
    const rgnGroundQueryNavMeshCreateParams unusedMesh{};
    const auto emptySelection = ground::selectAttachedTraversalLinks({}, unusedMesh, {});
    ok &= emptySelection && emptySelection->attached.vertices.capacity() == 0
          && emptySelection->attached.radii.capacity() == 0
          && emptySelection->attached.flags.capacity() == 0
          && emptySelection->attached.areas.capacity() == 0
          && emptySelection->attached.directions.capacity() == 0
          && emptySelection->attached.identifiers.capacity() == 0;
    if (!ok)
        std::cerr << "Traversal candidates must remain deterministic, aligned and budgeted\n";
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
