#include <beyond_the_stars/navigation/ground/build/ground_builder.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/query/ground_query_mesh_builder.h>
#include <beyond_the_stars/navigation/ground/traversal/ground_traversal_link_builder.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace {
using namespace beyond_the_stars;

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
    btsGroundBuildContext context;
    btsGroundBuildHeightfield field;
    constexpr std::array<float, 3> minimum{0, 0, 0};
    constexpr std::array<float, 3> maximum{6, 6, 6};
    constexpr float cellSize = 0.5F;
    constexpr float cellHeight = 0.2F;
    if (!btsGroundBuildCreateHeightfield(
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
            if (!btsGroundBuildAddSpan(
                    &context, field, x, z, 0, top, BTS_GROUND_BUILD_WALKABLE_AREA, 0))
                return false;
            if (scene == 4 && x < 6 && !btsGroundBuildAddSpan(&context, field, x, z, 12, 14, 0, 0))
                return false;
        }
    }
    btsGroundBuildConfig config{};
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
} // namespace

int main() {
    bool ok = true;
    for (int scene = 0; scene < 5; ++scene)
        ok &= scenario(scene);
    const btsGroundQueryNavMeshCreateParams unusedMesh{};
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
