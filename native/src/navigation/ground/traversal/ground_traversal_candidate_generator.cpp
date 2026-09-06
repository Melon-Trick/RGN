#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/traversal/ground_traversal_link_builder.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_builder.h>
#include <vector>

namespace beyond_the_stars::ground {
namespace {

// Half a circle is sufficient because each accepted pair is evaluated in both
// directions. Eight rays retain the cardinal, diagonal and half-diagonal cases
// without tracing several nearly identical rays from every 10 cm heightfield cell.
constexpr int directionCount = 8;
constexpr float pi = 3.14159265358979323846F;

struct TraversalRayStep {
    int offsetX{};
    int offsetZ{};
};

struct AgentFootprintCell {
    int offsetX{};
    int offsetZ{};
    int linearOffset{};
};

struct AgentFootprintStencil {
    int radius{};
    std::vector<AgentFootprintCell> cells;
};

struct TraversalRay {
    int firstOffsetX{};
    int firstOffsetZ{};
    std::vector<TraversalRayStep> steps;
};

struct WalkableSpanIndex {
    std::vector<std::size_t> offsets;
    std::vector<const btsGroundBuildSpan*> spans;
};

[[nodiscard]] bool inside(const btsGroundBuildHeightfield& field, int x, int z) noexcept {
    return x >= 0 && z >= 0 && x < field.width && z < field.height;
}

[[nodiscard]] std::size_t columnIndex(int x, int z, int width) noexcept {
    return static_cast<std::size_t>(x)
           + static_cast<std::size_t>(z) * static_cast<std::size_t>(width);
}

[[nodiscard]] bool hasHeadroom(const btsGroundBuildSpan& span, int requiredHeight) noexcept {
    return !span.next
           || static_cast<int>(span.next->smin) - static_cast<int>(span.smax) >= requiredHeight;
}

[[nodiscard]] bool isWalkable(const btsGroundBuildSpan& span, int requiredHeight) noexcept {
    return span.area != BTS_GROUND_BUILD_NULL_AREA && hasHeadroom(span, requiredHeight);
}

[[nodiscard]] WalkableSpanIndex buildWalkableSpanIndex(const btsGroundBuildHeightfield& field,
                                                       int requiredHeight) {
    WalkableSpanIndex result;
    const std::size_t columnCount =
        static_cast<std::size_t>(field.width) * static_cast<std::size_t>(field.height);
    result.offsets.reserve(columnCount + 1U);
    result.offsets.push_back(0);
    for (std::size_t column = 0; column < columnCount; ++column) {
        for (const btsGroundBuildSpan* span = field.spans[column]; span; span = span->next) {
            if (isWalkable(*span, requiredHeight))
                result.spans.push_back(span);
        }
        result.offsets.push_back(result.spans.size());
    }
    return result;
}

[[nodiscard]] float surfaceHeight(const btsGroundBuildHeightfield& field,
                                  const btsGroundBuildConfig& config,
                                  const btsGroundBuildSpan& span) noexcept {
    return field.bmin[1] + static_cast<float>(span.smax) * config.ch;
}

[[nodiscard]] const btsGroundBuildSpan* nearestWalkableSpan(const btsGroundBuildHeightfield& field,
                                                            const WalkableSpanIndex& walkable,
                                                            const btsGroundBuildConfig& config,
                                                            int x,
                                                            int z,
                                                            float height,
                                                            float maximumDifference) noexcept {
    if (!inside(field, x, z))
        return nullptr;
    const btsGroundBuildSpan* result{};
    float bestDifference = maximumDifference + config.ch;
    const std::size_t column = columnIndex(x, z, field.width);
    for (std::size_t index = walkable.offsets[column]; index < walkable.offsets[column + 1U];
         ++index) {
        const btsGroundBuildSpan* span = walkable.spans[index];
        const float difference = std::abs(surfaceHeight(field, config, *span) - height);
        if (difference <= maximumDifference && difference < bestDifference) {
            result = span;
            bestDifference = difference;
        }
    }
    return result;
}

[[nodiscard]] std::array<TraversalRay, directionCount>
buildTraversalRays(int maximumDistanceCells, float cellSize, float maximumDistance) {
    std::array<TraversalRay, directionCount> rays;
    const float allowedDistance = maximumDistance + cellSize * 0.25F;
    const float allowedDistanceSquared = allowedDistance * allowedDistance;
    for (int direction = 0; direction < directionCount; ++direction) {
        const float angle = pi * static_cast<float>(direction) / static_cast<float>(directionCount);
        const float directionX = std::cos(angle);
        const float directionZ = std::sin(angle);
        TraversalRay& ray = rays[static_cast<std::size_t>(direction)];
        ray.firstOffsetX = static_cast<int>(std::lround(directionX));
        ray.firstOffsetZ = static_cast<int>(std::lround(directionZ));
        ray.steps.reserve(static_cast<std::size_t>(maximumDistanceCells));
        int previousX{};
        int previousZ{};
        for (int distance = 1; distance <= maximumDistanceCells; ++distance) {
            const int offsetX =
                static_cast<int>(std::lround(directionX * static_cast<float>(distance)));
            const int offsetZ =
                static_cast<int>(std::lround(directionZ * static_cast<float>(distance)));
            if ((offsetX == previousX && offsetZ == previousZ) || (offsetX == 0 && offsetZ == 0))
                continue;
            previousX = offsetX;
            previousZ = offsetZ;
            const float distanceSquared =
                static_cast<float>(offsetX * offsetX + offsetZ * offsetZ) * cellSize * cellSize;
            if (distanceSquared <= allowedDistanceSquared)
                ray.steps.push_back({offsetX, offsetZ});
        }
    }
    return rays;
}

[[nodiscard]] AgentFootprintStencil
buildAgentFootprint(float agentRadius, float cellSize, int fieldWidth) {
    const int footprintRadius = static_cast<int>(std::ceil(agentRadius / cellSize));
    const int footprintDiameter = footprintRadius * 2 + 1;
    const float footprintLimit = agentRadius + cellSize * 0.5F;
    const float footprintLimitSquared = footprintLimit * footprintLimit;
    AgentFootprintStencil footprint;
    footprint.radius = footprintRadius;
    const auto footprintDiameterSize = static_cast<std::size_t>(footprintDiameter);
    footprint.cells.reserve(footprintDiameterSize * footprintDiameterSize);
    for (int offsetZ = -footprintRadius; offsetZ <= footprintRadius; ++offsetZ) {
        for (int offsetX = -footprintRadius; offsetX <= footprintRadius; ++offsetX) {
            const float sampleX = static_cast<float>(offsetX) * cellSize;
            const float sampleZ = static_cast<float>(offsetZ) * cellSize;
            if (sampleX * sampleX + sampleZ * sampleZ <= footprintLimitSquared)
                footprint.cells.push_back({offsetX, offsetZ, offsetX + offsetZ * fieldWidth});
        }
    }
    return footprint;
}

[[nodiscard]] bool samplesBoundary(int x, int z, const TraversalRay& ray, int stride) noexcept {
    if (stride <= 1)
        return true;
    // Sample along the tangent of this boundary, rather than on a global X/Z
    // lattice. A vertical edge therefore cannot accidentally keep every cell.
    const int tangentCoordinate = -x * ray.firstOffsetZ + z * ray.firstOffsetX;
    const int remainder = tangentCoordinate % stride;
    return remainder == 0;
}

[[nodiscard]] bool hasContinuousGroundRoute(const btsGroundBuildHeightfield& field,
                                            const WalkableSpanIndex& walkable,
                                            const btsGroundBuildConfig& config,
                                            int startX,
                                            int startZ,
                                            float startHeight,
                                            int endX,
                                            int endZ,
                                            float maximumClimb) noexcept {
    const int deltaX = endX - startX;
    const int deltaZ = endZ - startZ;
    const int steps = std::max(std::abs(deltaX), std::abs(deltaZ));
    float height = startHeight;
    int previousX = startX;
    int previousZ = startZ;
    for (int step = 1; step <= steps; ++step) {
        const float progress = static_cast<float>(step) / static_cast<float>(steps);
        const int x = startX + static_cast<int>(std::lround(static_cast<float>(deltaX) * progress));
        const int z = startZ + static_cast<int>(std::lround(static_cast<float>(deltaZ) * progress));
        if (x != previousX && z != previousZ) {
            if (!nearestWalkableSpan(field, walkable, config, x, previousZ, height, maximumClimb)
                || !nearestWalkableSpan(
                    field, walkable, config, previousX, z, height, maximumClimb))
                return false;
        }
        const btsGroundBuildSpan* surface =
            nearestWalkableSpan(field, walkable, config, x, z, height, maximumClimb);
        if (!surface)
            return false;
        height = surfaceHeight(field, config, *surface);
        previousX = x;
        previousZ = z;
    }
    return true;
}

[[nodiscard]] bool columnIntersectsAgent(const btsGroundBuildHeightfield& field,
                                         int columnIndex,
                                         float bodyBottomCell,
                                         float bodyTopCell) noexcept {
    for (const btsGroundBuildSpan* span = field.spans[columnIndex]; span; span = span->next) {
        if (static_cast<float>(span->smax) > bodyBottomCell
            && static_cast<float>(span->smin) < bodyTopCell)
            return true;
    }
    return false;
}

[[nodiscard]] bool footprintIntersectsAgent(const btsGroundBuildHeightfield& field,
                                            const AgentFootprintStencil& footprint,
                                            int centerX,
                                            int centerZ,
                                            float bodyBottomCell,
                                            float bodyTopCell) noexcept {
    const bool entirelyInside = centerX >= footprint.radius && centerZ >= footprint.radius
                                && centerX + footprint.radius < field.width
                                && centerZ + footprint.radius < field.height;
    if (entirelyInside) {
        const int centerIndex = centerX + centerZ * field.width;
        return std::ranges::any_of(footprint.cells, [&](const AgentFootprintCell& cell) {
            return columnIntersectsAgent(
                field, centerIndex + cell.linearOffset, bodyBottomCell, bodyTopCell);
        });
    }
    return std::ranges::any_of(footprint.cells, [&](const AgentFootprintCell& cell) {
        const int x = centerX + cell.offsetX;
        const int z = centerZ + cell.offsetZ;
        return !inside(field, x, z)
               || columnIntersectsAgent(field, x + z * field.width, bodyBottomCell, bodyTopCell);
    });
}

[[nodiscard]] bool trajectoryClear(const btsGroundBuildHeightfield& field,
                                   const btsGroundBuildConfig& config,
                                   const GroundBuildSettings& settings,
                                   const AgentFootprintStencil& footprint,
                                   const std::array<float, 3>& start,
                                   const std::array<float, 3>& end,
                                   bool jumping) noexcept {
    const float deltaX = end[0] - start[0];
    const float deltaZ = end[2] - start[2];
    const float horizontalDistance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);
    const int samples = std::max(
        4, static_cast<int>(std::ceil(horizontalDistance / std::max(config.cs * 0.4F, 0.025F))));
    const float progressStep = 1.0F / static_cast<float>(samples);
    const float inverseCellSize = 1.0F / config.cs;
    const float inverseCellHeight = 1.0F / config.ch;
    const float agentHeightCells = settings.agentHeight * inverseCellHeight;
    const float heightChange = end[1] - start[1];
    // Prefer the lowest arc that clears the requested ledge. A maximum-height
    // arc rejects ordinary Minecraft step-jumps under a two-block canopy even
    // though the actor can land before its head reaches the ceiling.
    const float lift = jumping ? std::max(config.ch, std::abs(heightChange) * 0.5F + config.ch)
                               : std::min(0.25F, settings.maximumJumpRise * 0.25F);
    const float ledgeClearance =
        jumping ? 0.0F
                : std::min(0.8F, (settings.agentRadius + config.cs * 0.5F) / horizontalDistance);
    int sweptCenterX{};
    int sweptCenterZ{};
    float sweptBodyBottomCell{};
    float sweptBodyTopCell{};
    bool hasSweptCell{};

    const auto flushSweptCell = [&] {
        return hasSweptCell
               && footprintIntersectsAgent(field,
                                           footprint,
                                           sweptCenterX,
                                           sweptCenterZ,
                                           sweptBodyBottomCell,
                                           sweptBodyTopCell);
    };
    for (int sample = 1; sample < samples; ++sample) {
        const float progress = static_cast<float>(sample) * progressStep;
        const float x = start[0] + deltaX * progress;
        const float z = start[2] + deltaZ * progress;
        float feet{};
        if (jumping) {
            const float verticalProgress =
                heightChange > settings.maximumClimb ? std::min(1.0F, progress * 4.0F) : progress;
            const float arcLift = heightChange > settings.maximumClimb ? 0.0F : lift;
            feet = start[1] + heightChange * verticalProgress
                   + 4.0F * arcLift * progress * (1.0F - progress);
        } else {
            const float fallingProgress =
                std::max(0.0F, progress - ledgeClearance) / (1.0F - ledgeClearance);
            feet = start[1] + heightChange * fallingProgress * fallingProgress;
        }
        const int centerX = static_cast<int>(std::floor((x - field.bmin[0]) * inverseCellSize));
        const int centerZ = static_cast<int>(std::floor((z - field.bmin[2]) * inverseCellSize));
        const float feetCell = (feet - field.bmin[1]) * inverseCellHeight;
        const float bodyBottomCell = feetCell + 0.25F;
        const float bodyTopCell = feetCell + agentHeightCells - 0.25F;
        if (hasSweptCell && centerX == sweptCenterX && centerZ == sweptCenterZ
            && bodyBottomCell <= sweptBodyTopCell && bodyTopCell >= sweptBodyBottomCell) {
            sweptBodyBottomCell = std::min(sweptBodyBottomCell, bodyBottomCell);
            sweptBodyTopCell = std::max(sweptBodyTopCell, bodyTopCell);
        } else {
            if (flushSweptCell())
                return false;
            sweptCenterX = centerX;
            sweptCenterZ = centerZ;
            sweptBodyBottomCell = bodyBottomCell;
            sweptBodyTopCell = bodyTopCell;
            hasSweptCell = true;
        }
    }
    return !flushSweptCell();
}

[[nodiscard]] std::uint64_t candidateHash(int x,
                                          int z,
                                          const std::array<float, 3>& start,
                                          const std::array<float, 3>& end,
                                          unsigned int kind) noexcept {
    std::uint64_t value = static_cast<std::uint64_t>(static_cast<unsigned int>(x));
    value = (value << 32U) ^ static_cast<unsigned int>(z);
    value ^= static_cast<std::uint64_t>(std::bit_cast<unsigned int>(start[1])) << 1U;
    value ^= static_cast<std::uint64_t>(std::bit_cast<unsigned int>(end[1])) << 17U;
    value ^= static_cast<std::uint64_t>(kind) << 63U;
    value ^= value >> 30U;
    value *= UINT64_C(0xbf58476d1ce4e5b9);
    value ^= value >> 27U;
    value *= UINT64_C(0x94d049bb133111eb);
    return value ^ (value >> 31U);
}

} // namespace

TraversalLinkBuffer generateTraversalLinks(const btsGroundBuildHeightfield& heightfield,
                                           const btsGroundBuildConfig& config,
                                           const GroundBuildSettings& settings,
                                           std::size_t maximumCandidates) {
    TraversalLinkBuffer links;
    if (maximumCandidates == 0 || settings.maximumJumpDistance < config.cs)
        return links;

    std::uint64_t observedCandidates{};
    const float attachmentRadius =
        std::max(config.cs,
                 std::min(settings.maximumJumpDistance,
                          std::max(settings.agentRadius + config.cs * 2.0F, config.cs * 2.0F)));
    const float maximumJumpRise = settings.maximumJumpRise + config.ch * 0.5F;
    const float maximumFallDistance = settings.maximumFallDistance + config.ch * 0.5F;
    const int maximumDistanceCells =
        std::max(1, static_cast<int>(std::ceil(settings.maximumJumpDistance / config.cs)));
    const int boundarySamplingStride = std::max(
        1, static_cast<int>(std::floor(std::max(settings.agentRadius, config.cs) / config.cs)));
    const auto traversalRays =
        buildTraversalRays(maximumDistanceCells, config.cs, settings.maximumJumpDistance);
    const auto agentFootprint =
        buildAgentFootprint(settings.agentRadius, config.cs, heightfield.width);
    const WalkableSpanIndex walkable = buildWalkableSpanIndex(heightfield, config.walkableHeight);

    const auto appendDirected = [&](int x,
                                    int z,
                                    const std::array<float, 3>& start,
                                    const std::array<float, 3>& end,
                                    unsigned int kind,
                                    bool bidirectional) {
        ++observedCandidates;
        const std::uint64_t hash = candidateHash(x, z, start, end, kind);
        const std::size_t slot = links.size() < maximumCandidates
                                     ? links.size()
                                     : static_cast<std::size_t>(hash % observedCandidates);
        if (slot >= maximumCandidates)
            return;
        if (slot == links.size()) {
            // Grow only for admitted candidates, doubling up to the reservoir limit. An empty
            // result owns no link arrays; amortized O(1) insertion preserves every candidate,
            // hash and replacement slot while avoiding O(limit) storage on sparse tiles.
            if (links.size() == links.radii.capacity()) {
                const auto size = links.size();
                links.reserve(size == 0 ? 1 : size + std::min(size, maximumCandidates - size));
            }
            links.vertices.resize(links.vertices.size() + 6U);
            links.radii.push_back(attachmentRadius);
            links.flags.push_back(1);
            links.areas.push_back(0);
            links.directions.push_back(bidirectional ? 1 : 0);
            links.identifiers.push_back(static_cast<unsigned int>(slot + 1U));
        }
        const std::size_t offset = slot * 6U;
        std::copy(start.begin(),
                  start.end(),
                  links.vertices.begin() + static_cast<std::ptrdiff_t>(offset));
        std::copy(end.begin(),
                  end.end(),
                  links.vertices.begin() + static_cast<std::ptrdiff_t>(offset + 3U));
    };

    const auto considerPair = [&](int x,
                                  int z,
                                  const btsGroundBuildSpan& first,
                                  int targetX,
                                  int targetZ,
                                  const btsGroundBuildSpan& second) {
        const float firstHeight = surfaceHeight(heightfield, config, first);
        const float secondHeight = surfaceHeight(heightfield, config, second);
        if (hasContinuousGroundRoute(heightfield,
                                     walkable,
                                     config,
                                     x,
                                     z,
                                     firstHeight,
                                     targetX,
                                     targetZ,
                                     settings.maximumClimb + config.ch * 0.5F))
            return false;

        const std::array<float, 3> firstPoint{
            heightfield.bmin[0] + (static_cast<float>(x) + 0.5F) * config.cs,
            firstHeight,
            heightfield.bmin[2] + (static_cast<float>(z) + 0.5F) * config.cs};
        const std::array<float, 3> secondPoint{
            heightfield.bmin[0] + (static_cast<float>(targetX) + 0.5F) * config.cs,
            secondHeight,
            heightfield.bmin[2] + (static_cast<float>(targetZ) + 0.5F) * config.cs};
        const float heightChange = secondHeight - firstHeight;
        const bool forward = heightChange <= maximumJumpRise && heightChange >= -maximumFallDistance
                             && trajectoryClear(heightfield,
                                                config,
                                                settings,
                                                agentFootprint,
                                                firstPoint,
                                                secondPoint,
                                                heightChange >= -settings.maximumClimb);
        const bool reverse = -heightChange <= maximumJumpRise
                             && -heightChange >= -maximumFallDistance
                             && trajectoryClear(heightfield,
                                                config,
                                                settings,
                                                agentFootprint,
                                                secondPoint,
                                                firstPoint,
                                                -heightChange >= -settings.maximumClimb);
        if (forward && reverse) {
            appendDirected(x, z, firstPoint, secondPoint, 0U, true);
        } else if (forward) {
            appendDirected(x, z, firstPoint, secondPoint, 0U, false);
        } else if (reverse) {
            appendDirected(targetX, targetZ, secondPoint, firstPoint, 0U, false);
        }
        return forward || reverse;
    };

    for (int z = 0; z < heightfield.height; ++z) {
        for (int x = 0; x < heightfield.width; ++x) {
            const std::size_t startColumn = columnIndex(x, z, heightfield.width);
            for (std::size_t startIndex = walkable.offsets[startColumn];
                 startIndex < walkable.offsets[startColumn + 1U];
                 ++startIndex) {
                const btsGroundBuildSpan* start = walkable.spans[startIndex];
                const float startHeight = surfaceHeight(heightfield, config, *start);
                for (const TraversalRay& ray : traversalRays) {
                    // A traversal link is only useful when the ray leaves the
                    // continuously walkable surface. This rejects the dominant
                    // terrain-interior work before any long ray or swept-agent
                    // trajectory test is performed.
                    if (nearestWalkableSpan(heightfield,
                                            walkable,
                                            config,
                                            x + ray.firstOffsetX,
                                            z + ray.firstOffsetZ,
                                            startHeight,
                                            settings.maximumClimb + config.ch * 0.5F))
                        continue;
                    // Keep the complete directional search, but evaluate one
                    // representative per agent radius along this specific edge.
                    if (!samplesBoundary(x, z, ray, boundarySamplingStride))
                        continue;
                    for (const TraversalRayStep& step : ray.steps) {
                        const int targetX = x + step.offsetX;
                        const int targetZ = z + step.offsetZ;
                        if (!inside(heightfield, targetX, targetZ))
                            continue;

                        bool accepted{};
                        const std::size_t targetColumn =
                            columnIndex(targetX, targetZ, heightfield.width);
                        for (std::size_t targetIndex = walkable.offsets[targetColumn];
                             targetIndex < walkable.offsets[targetColumn + 1U];
                             ++targetIndex) {
                            const btsGroundBuildSpan* target = walkable.spans[targetIndex];
                            accepted =
                                considerPair(x, z, *start, targetX, targetZ, *target) || accepted;
                        }
                        if (accepted)
                            break;
                    }
                }
            }
        }
    }
    return links;
}

} // namespace beyond_the_stars::ground
