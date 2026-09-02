#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/traversal/ground_traversal_link_builder.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_builder.h>
#include <ground_query.h>
#include <ground_query_allocation.h>
#include <ground_query_mesh.h>
#include <ground_query_mesh_builder.h>
#include <ground_query_status.h>
#include <limits>
#include <memory>
#include <optional>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::ground {
namespace {

[[nodiscard]] bool hasHeadroom(const btsGroundBuildSpan& span, int requiredHeight) {
    return !span.next
           || static_cast<int>(span.next->smin) - static_cast<int>(span.smax) >= requiredHeight;
}

[[nodiscard]] std::uint64_t traversalLinkHash(const TraversalLinkBuffer& links,
                                              std::size_t index) noexcept {
    const std::size_t offset = index * 6U;
    std::uint64_t hash = UINT64_C(0x9e3779b97f4a7c15);
    for (std::size_t component = 0; component < 6U; ++component) {
        hash ^= static_cast<std::uint64_t>(
                    std::bit_cast<unsigned int>(links.vertices[offset + component]))
                + UINT64_C(0x9e3779b97f4a7c15) + (hash << 6U) + (hash >> 2U);
    }
    hash ^= static_cast<std::uint64_t>(links.identifiers[index]) << 17U;
    hash ^= hash >> 30U;
    hash *= UINT64_C(0xbf58476d1ce4e5b9);
    hash ^= hash >> 27U;
    hash *= UINT64_C(0x94d049bb133111eb);
    return hash ^ (hash >> 31U);
}

struct ProjectedTraversalEndpoint {
    btsGroundQueryPolyRef polygon{};
    std::array<float, 3> position{};
    float errorSquared{};
};

struct TraversalClusterKey {
    btsGroundQueryPolyRef startPolygon{};
    btsGroundQueryPolyRef endPolygon{};
    int spatialX{};
    int spatialZ{};

    [[nodiscard]] bool operator==(const TraversalClusterKey& other) const noexcept {
        return startPolygon == other.startPolygon && endPolygon == other.endPolygon
               && spatialX == other.spatialX && spatialZ == other.spatialZ;
    }
};

struct TraversalClusterKeyHash {
    [[nodiscard]] std::size_t operator()(const TraversalClusterKey& key) const noexcept {
        std::uint64_t hash = static_cast<std::uint64_t>(key.startPolygon);
        hash ^= static_cast<std::uint64_t>(key.endPolygon) + UINT64_C(0x9e3779b97f4a7c15)
                + (hash << 6U) + (hash >> 2U);
        hash ^= static_cast<std::uint32_t>(key.spatialX) + UINT64_C(0x9e3779b97f4a7c15)
                + (hash << 6U) + (hash >> 2U);
        hash ^= static_cast<std::uint32_t>(key.spatialZ) + UINT64_C(0x9e3779b97f4a7c15)
                + (hash << 6U) + (hash >> 2U);
        return static_cast<std::size_t>(hash ^ (hash >> 32U));
    }
};

struct ClusteredTraversalLink {
    std::size_t candidateIndex{};
    std::array<float, 3> start{};
    std::array<float, 3> end{};
    float projectionError{};
    std::uint64_t stableHash{};
};

[[nodiscard]] int spatialCluster(float coordinate, float spacing) noexcept {
    const double cluster =
        std::floor(static_cast<double>(coordinate) / static_cast<double>(spacing));
    return static_cast<int>(std::clamp(cluster,
                                       static_cast<double>(std::numeric_limits<int>::min()),
                                       static_cast<double>(std::numeric_limits<int>::max())));
}

} // namespace

std::size_t TraversalLinkBuffer::size() const noexcept {
    return radii.size();
}

void TraversalLinkBuffer::reserve(std::size_t capacity) {
    vertices.reserve(capacity * 6U);
    radii.reserve(capacity);
    flags.reserve(capacity);
    areas.reserve(capacity);
    directions.reserve(capacity);
    identifiers.reserve(capacity);
}

void TraversalLinkBuffer::append(const TraversalLinkBuffer& source, std::size_t index) {
    const std::size_t vertexOffset = index * 6U;
    vertices.insert(vertices.end(),
                    source.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset),
                    source.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset + 6U));
    radii.push_back(source.radii[index]);
    flags.push_back(source.flags[index]);
    areas.push_back(source.areas[index]);
    directions.push_back(source.directions[index]);
    identifiers.push_back(source.identifiers[index]);
}

void TraversalLinkBuffer::replace(std::size_t destination,
                                  const TraversalLinkBuffer& source,
                                  std::size_t index) {
    const std::size_t sourceOffset = index * 6U;
    const std::size_t destinationOffset = destination * 6U;
    std::copy_n(source.vertices.begin() + static_cast<std::ptrdiff_t>(sourceOffset),
                std::size_t{6},
                vertices.begin() + static_cast<std::ptrdiff_t>(destinationOffset));
    radii[destination] = source.radii[index];
    flags[destination] = source.flags[index];
    areas[destination] = source.areas[index];
    directions[destination] = source.directions[index];
    identifiers[destination] = source.identifiers[index];
}

TraversalLinkBuffer generateTraversalLinks(const btsGroundBuildHeightfield& heightfield,
                                           const btsGroundBuildConfig& config,
                                           const GroundBuildSettings& settings,
                                           std::size_t maximumCandidates) {
    TraversalLinkBuffer links;
    if (maximumCandidates == 0
        || (settings.maximumJumpRise <= settings.maximumClimb
            && settings.maximumFallDistance <= settings.maximumClimb))
        return links;

    const int samplingStride = std::max(
        1,
        static_cast<int>(std::ceil(std::max(config.cs, settings.agentRadius * 2.0F) / config.cs)));
    const float attachmentRadius =
        std::max(config.cs,
                 std::min(std::max(settings.maximumJumpDistance, config.cs),
                          std::max(settings.agentRadius + config.cs * 2.0F, config.cs * 2.0F)));
    const float minimumDiscontinuity = settings.maximumClimb + config.ch * 0.5F;
    const float maximumJumpRise = settings.maximumJumpRise + config.ch * 0.5F;
    const float maximumFallDistance = settings.maximumFallDistance + config.ch * 0.5F;

    links.reserve(maximumCandidates);
    std::uint64_t observedCandidates{};

    const auto appendDirected =
        [&](int x, int z, const float* start, const float* end, unsigned int kind) {
            ++observedCandidates;
            std::uint64_t sample = static_cast<std::uint64_t>(static_cast<unsigned int>(x));
            sample = (sample << 32U) ^ static_cast<unsigned int>(z);
            sample ^= static_cast<std::uint64_t>(std::bit_cast<unsigned int>(start[1])) << 1U;
            sample ^= static_cast<std::uint64_t>(std::bit_cast<unsigned int>(end[1])) << 17U;
            sample ^= static_cast<std::uint64_t>(kind) << 63U;
            sample ^= sample >> 30U;
            sample *= UINT64_C(0xbf58476d1ce4e5b9);
            sample ^= sample >> 27U;
            sample *= UINT64_C(0x94d049bb133111eb);
            sample ^= sample >> 31U;
            const std::size_t slot = links.size() < maximumCandidates
                                         ? links.size()
                                         : static_cast<std::size_t>(sample % observedCandidates);
            if (slot >= maximumCandidates)
                return;
            if (slot == links.size()) {
                links.vertices.resize(links.vertices.size() + 6U);
                links.radii.push_back(attachmentRadius);
                links.flags.push_back(1);
                links.areas.push_back(0);
                links.directions.push_back(0);
                links.identifiers.push_back(static_cast<unsigned int>(slot + 1U));
            }
            const std::size_t vertexOffset = slot * 6U;
            std::copy(start,
                      start + 3,
                      links.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset));
            std::copy(end,
                      end + 3,
                      links.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset + 3U));
        };

    const auto append = [&](int x,
                            int z,
                            int neighbourX,
                            int neighbourZ,
                            const btsGroundBuildSpan& first,
                            const btsGroundBuildSpan& second) {
        const float firstHeight = heightfield.bmin[1] + static_cast<float>(first.smax) * config.ch;
        const float secondHeight =
            heightfield.bmin[1] + static_cast<float>(second.smax) * config.ch;
        const float rise = std::abs(secondHeight - firstHeight);
        if (rise <= minimumDiscontinuity)
            return;

        const float firstX = heightfield.bmin[0] + (static_cast<float>(x) + 0.5F) * config.cs;
        const float firstZ = heightfield.bmin[2] + (static_cast<float>(z) + 0.5F) * config.cs;
        const float secondX =
            heightfield.bmin[0] + (static_cast<float>(neighbourX) + 0.5F) * config.cs;
        const float secondZ =
            heightfield.bmin[2] + (static_cast<float>(neighbourZ) + 0.5F) * config.cs;
        const bool firstIsLower = firstHeight < secondHeight;
        const float lower[3]{firstIsLower ? firstX : secondX,
                             firstIsLower ? firstHeight : secondHeight,
                             firstIsLower ? firstZ : secondZ};
        const float upper[3]{firstIsLower ? secondX : firstX,
                             firstIsLower ? secondHeight : firstHeight,
                             firstIsLower ? secondZ : firstZ};

        if (rise <= maximumJumpRise && settings.maximumJumpDistance >= config.cs)
            appendDirected(x, z, lower, upper, 0U);
        if (rise <= maximumFallDistance)
            appendDirected(x, z, upper, lower, 1U);
    };

    for (int z = 0; z < heightfield.height; ++z) {
        for (int x = 0; x < heightfield.width; ++x) {
            for (int direction = 0; direction < 2; ++direction) {
                const int neighbourX = x + (direction == 0 ? 1 : 0);
                const int neighbourZ = z + (direction == 1 ? 1 : 0);
                if (neighbourX >= heightfield.width || neighbourZ >= heightfield.height)
                    continue;
                const int samplingCoordinate = direction == 0 ? z : x;
                if (samplingCoordinate % samplingStride != 0)
                    continue;
                const btsGroundBuildSpan* first = heightfield.spans[x + z * heightfield.width];
                const btsGroundBuildSpan* second =
                    heightfield.spans[neighbourX + neighbourZ * heightfield.width];
                for (const btsGroundBuildSpan* left = first; left; left = left->next) {
                    if (left->area == BTS_GROUND_BUILD_NULL_AREA
                        || !hasHeadroom(*left, config.walkableHeight))
                        continue;
                    for (const btsGroundBuildSpan* right = second; right; right = right->next) {
                        if (right->area == BTS_GROUND_BUILD_NULL_AREA
                            || !hasHeadroom(*right, config.walkableHeight))
                            continue;
                        append(x, z, neighbourX, neighbourZ, *left, *right);
                    }
                }
            }
        }
    }
    return links;
}

std::optional<TraversalLinkSelection>
selectAttachedTraversalLinks(const TraversalLinkBuffer& candidates,
                             const btsGroundQueryNavMeshCreateParams& sourceParameters,
                             const GroundBuildSettings& settings) {
    TraversalLinkSelection selection;
    selection.attached.reserve(settings.maximumGeneratedLinks);
    constexpr std::size_t maximumRejectedDiagnostics = 2'048U;
    selection.rejected.reserve(std::min(candidates.size(), maximumRejectedDiagnostics));
    if (candidates.size() == 0)
        return selection;

    btsGroundQueryNavMeshCreateParams baseParameters = sourceParameters;
    baseParameters.offMeshConVerts = nullptr;
    baseParameters.offMeshConRad = nullptr;
    baseParameters.offMeshConFlags = nullptr;
    baseParameters.offMeshConAreas = nullptr;
    baseParameters.offMeshConDir = nullptr;
    baseParameters.offMeshConUserID = nullptr;
    baseParameters.offMeshConCount = 0;
    unsigned char* baseData{};
    int baseDataSize{};
    if (!btsGroundQueryCreateNavMeshData(&baseParameters, &baseData, &baseDataSize))
        return std::nullopt;

    std::unique_ptr<btsGroundQueryNavMesh, decltype(&btsGroundQueryFreeNavMesh)> mesh(
        btsGroundQueryAllocNavMesh(), &btsGroundQueryFreeNavMesh);
    if (!mesh) {
        btsGroundQueryFree(baseData);
        return std::nullopt;
    }
    if (btsGroundQueryStatusFailed(
            mesh->init(baseData, baseDataSize, BTS_GROUND_QUERY_TILE_FREE_DATA))) {
        btsGroundQueryFree(baseData);
        return std::nullopt;
    }
    std::unique_ptr<btsGroundQueryNavMeshQuery, decltype(&btsGroundQueryFreeNavMeshQuery)> query(
        btsGroundQueryAllocNavMeshQuery(), &btsGroundQueryFreeNavMeshQuery);
    const int queryNodes =
        static_cast<int>(std::min<std::size_t>(settings.maximumPathPolygons, 65'535U));
    if (!query || btsGroundQueryStatusFailed(query->init(mesh.get(), queryNodes)))
        return std::nullopt;

    btsGroundQueryQueryFilter filter;
    filter.setIncludeFlags(1);
    filter.setExcludeFlags(0);
    const auto projectEndpoint = [&](const float* endpoint,
                                     float radius) -> std::optional<ProjectedTraversalEndpoint> {
        const float extent[3]{radius, settings.maximumClimb, radius};
        btsGroundQueryPolyRef reference{};
        float nearest[3]{};
        if (btsGroundQueryStatusFailed(
                query->findNearestPoly(endpoint, extent, &filter, &reference, nearest))
            || reference == 0)
            return std::nullopt;
        const float x = nearest[0] - endpoint[0];
        const float y = nearest[1] - endpoint[1];
        const float z = nearest[2] - endpoint[2];
        const float horizontalError = x * x + z * z;
        if (horizontalError > radius * radius)
            return std::nullopt;
        return ProjectedTraversalEndpoint{
            reference, {nearest[0], nearest[1], nearest[2]}, horizontalError + y * y};
    };

    std::uint64_t observedRejected{};
    const auto recordRejected = [&](std::size_t index,
                                    const float* start,
                                    const float* end,
                                    bool startAttached,
                                    bool endAttached) {
        ++observedRejected;
        const GroundDebugLink rejected{{start[0], start[2], start[1]},
                                       {end[0], end[2], end[1]},
                                       candidates.radii[index],
                                       candidates.identifiers[index],
                                       candidates.directions[index] != 0,
                                       false,
                                       startAttached,
                                       endAttached};
        const std::uint64_t hash = traversalLinkHash(candidates, index);
        const std::size_t slot = selection.rejected.size() < maximumRejectedDiagnostics
                                     ? selection.rejected.size()
                                     : static_cast<std::size_t>(hash % observedRejected);
        if (slot >= maximumRejectedDiagnostics)
            return;
        if (slot == selection.rejected.size())
            selection.rejected.push_back(rejected);
        else
            selection.rejected[slot] = rejected;
    };

    const float clusterSpacing =
        std::max({sourceParameters.cs * 4.0F, settings.agentRadius * 2.0F, 0.5F});
    std::unordered_map<TraversalClusterKey, ClusteredTraversalLink, TraversalClusterKeyHash>
        clusters;
    clusters.reserve(std::min(candidates.size(), settings.maximumGeneratedLinks * 2U));
    for (std::size_t index = 0; index < candidates.size(); ++index) {
        const std::size_t offset = index * 6U;
        const float* start = candidates.vertices.data() + offset;
        const float* end = start + 3;
        const auto projectedStart = projectEndpoint(start, candidates.radii[index]);
        const auto projectedEnd = projectEndpoint(end, candidates.radii[index]);
        const bool startAttached = projectedStart.has_value();
        const bool endAttached = projectedEnd.has_value();
        if (!startAttached || !endAttached) {
            recordRejected(index, start, end, startAttached, endAttached);
            continue;
        }
        if (projectedStart->polygon == projectedEnd->polygon)
            continue;

        const float midpointX = (projectedStart->position[0] + projectedEnd->position[0]) * 0.5F;
        const float midpointZ = (projectedStart->position[2] + projectedEnd->position[2]) * 0.5F;
        const TraversalClusterKey key{projectedStart->polygon,
                                      projectedEnd->polygon,
                                      spatialCluster(midpointX, clusterSpacing),
                                      spatialCluster(midpointZ, clusterSpacing)};
        const std::uint64_t hash = traversalLinkHash(candidates, index);
        const float projectionError = projectedStart->errorSquared + projectedEnd->errorSquared;
        const ClusteredTraversalLink clustered{
            index, projectedStart->position, projectedEnd->position, projectionError, hash};
        const auto existing = clusters.find(key);
        if (existing == clusters.end()) {
            clusters.emplace(key, clustered);
        } else if (projectionError < existing->second.projectionError
                   || (projectionError == existing->second.projectionError
                       && hash < existing->second.stableHash)) {
            existing->second = clustered;
        }
    }

    std::vector<ClusteredTraversalLink> selected;
    selected.reserve(clusters.size());
    for (const auto& [key, link] : clusters) {
        static_cast<void>(key);
        selected.push_back(link);
    }
    std::ranges::sort(selected, [](const auto& left, const auto& right) {
        return std::tie(left.stableHash, left.candidateIndex)
               < std::tie(right.stableHash, right.candidateIndex);
    });
    if (selected.size() > settings.maximumGeneratedLinks)
        selected.resize(settings.maximumGeneratedLinks);
    std::ranges::sort(selected, {}, &ClusteredTraversalLink::candidateIndex);

    const float finalAttachmentRadius = std::max(sourceParameters.cs, 0.05F);
    for (const ClusteredTraversalLink& link : selected) {
        selection.attached.append(candidates, link.candidateIndex);
        const std::size_t destination = selection.attached.size() - 1U;
        const std::size_t offset = destination * 6U;
        const auto destinationOffset = static_cast<std::ptrdiff_t>(offset);
        std::copy(link.start.begin(),
                  link.start.end(),
                  selection.attached.vertices.begin() + destinationOffset);
        std::copy(link.end.begin(),
                  link.end.end(),
                  selection.attached.vertices.begin() + destinationOffset + 3);
        selection.attached.radii[destination] = finalAttachmentRadius;
    }
    return selection;
}

} // namespace beyond_the_stars::ground
