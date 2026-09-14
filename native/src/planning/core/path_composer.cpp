#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/path_composer.h>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace beyond_the_stars::detail {
namespace {

bool samePathPoint(const PathPoint& lhs, const PathPoint& rhs) noexcept {
    // A proximity merge can move an already retained action endpoint, or silently drop an
    // authored connector. Only identical positions can share topology/action point indices.
    return lhs.volume == rhs.volume && lhs.position == rhs.position;
}

void appendRevision(Path& destination, PathVolumeRevision revision) {
    if (revision.volume == 0 || revision.revision == 0)
        return;
    if (std::find(destination.volumeRevisions.begin(), destination.volumeRevisions.end(), revision)
        == destination.volumeRevisions.end())
        destination.volumeRevisions.push_back(revision);
}

void appendSegmentRevisions(Path& destination, const Path& segment) {
    for (const PathVolumeRevision revision : segment.volumeRevisions)
        appendRevision(destination, revision);

    if (segment.volumeRevisions.empty() && segment.volumeRevision != 0) {
        const auto point = std::find_if(segment.points.begin(),
                                        segment.points.end(),
                                        [](const PathPoint& value) { return value.volume != 0; });
        if (point != segment.points.end())
            appendRevision(destination, {point->volume, segment.volumeRevision});
    }

    destination.volumeRevision =
        destination.volumeRevisions.size() == 1 ? destination.volumeRevisions.front().revision : 0;
}

void appendPostProcessStats(Path& destination, const Path& segment) {
    destination.postProcess.rawPointCount += segment.postProcess.rawPointCount;
    destination.postProcess.shortcutAttempts += segment.postProcess.shortcutAttempts;
    destination.postProcess.acceptedShortcuts += segment.postProcess.acceptedShortcuts;
    destination.postProcess.smoothingAttempts += segment.postProcess.smoothingAttempts;
    destination.postProcess.acceptedSmoothSegments += segment.postProcess.acceptedSmoothSegments;
    destination.postProcess.validationSamples += segment.postProcess.validationSamples;
    destination.postProcess.revertedToRawPath =
        destination.postProcess.revertedToRawPath || segment.postProcess.revertedToRawPath;
}

void appendCorridor(Path& destination, const Path& segment) {
    const bool hadCorridor = !destination.corridor.empty();
    if (!segment.corridor.empty()) {
        destination.minimumClearance =
            hadCorridor ? std::min(destination.minimumClearance, segment.minimumClearance)
                        : segment.minimumClearance;
    }
    for (const NavigationPathCorridorSample& sample : segment.corridor) {
        if (!destination.corridor.empty()) {
            auto& previous = destination.corridor.back();
            if (previous.volume == sample.volume && previous.voxel == sample.voxel
                && previous.referenceFrame == sample.referenceFrame
                && previous.center == sample.center) {
                previous.availableRadius =
                    std::min(previous.availableRadius, sample.availableRadius);
                continue;
            }
        }
        destination.corridor.push_back(sample);
    }
}

void appendDiagnostics(Path& destination, const Path& segment) {
    destination.expandedNodes += segment.expandedNodes;
    destination.lineOfSightChecks += segment.lineOfSightChecks;
    destination.hierarchyExpandedNodes += segment.hierarchyExpandedNodes;
    destination.hierarchyFallback = destination.hierarchyFallback || segment.hierarchyFallback;
    if (segment.hierarchyLayer != NodeAddress::invalidLayer
        && (destination.hierarchyLayer == NodeAddress::invalidLayer
            || segment.hierarchyLayer > destination.hierarchyLayer))
        destination.hierarchyLayer = segment.hierarchyLayer;
}

} // namespace

AppendedPathRange PathComposer::appendSegment(Path& destination, const Path& segment) {
    if (segment.points.empty() || !validPathDiscontinuities(segment))
        return {};

    const float segmentLength = segment.length > 0.0F ? segment.length : pathLength(segment);
    destination.length += segmentLength;
    destination.cost += segment.cost;
    appendDiagnostics(destination, segment);
    appendPostProcessStats(destination, segment);
    appendCorridor(destination, segment);
    appendSegmentRevisions(destination, segment);

    std::size_t sourceIndex{};
    std::size_t first = destination.points.size();
    if (!destination.points.empty()
        && samePathPoint(destination.points.back(), segment.points.front())) {
        destination.points.back() = segment.points.front();
        sourceIndex = 1;
        first = destination.points.size() - 1;
    }
    for (const PathPortalTraversal& traversal : segment.portalTraversals)
        if (traversal.pathPointIndex < segment.points.size())
            destination.portalTraversals.push_back(
                {traversal.portal, first + traversal.pathPointIndex});
    for (const auto& span : segment.topology)
        if (span.geometry.snapshot && span.firstPathPoint <= span.lastPathPoint
            && span.lastPathPoint < segment.points.size())
            destination.topology.push_back(
                {first + span.firstPathPoint, first + span.lastPathPoint, span.geometry});
    for (auto traversal : segment.discontinuities) {
        traversal.entryPathPoint += first;
        traversal.exitPathPoint += first;
        destination.discontinuities.push_back(traversal);
    }
    destination.points.insert(destination.points.end(),
                              segment.points.begin() + static_cast<std::ptrdiff_t>(sourceIndex),
                              segment.points.end());
    destination.postProcess.finalPointCount = destination.points.size();
    return {first, destination.points.size() - 1, true};
}

std::size_t
PathComposer::appendConnector(Path& destination, PathPoint point, float additionalCost) {
    if (destination.points.empty()) {
        destination.points.push_back(std::move(point));
        destination.cost += additionalCost;
        destination.postProcess.finalPointCount = destination.points.size();
        return 0;
    }

    const float connectorLength = distance(destination.points.back().position, point.position);
    destination.length += connectorLength;
    destination.cost += connectorLength + additionalCost;
    if (!samePathPoint(destination.points.back(), point))
        destination.points.push_back(std::move(point));
    destination.postProcess.finalPointCount = destination.points.size();
    return destination.points.size() - 1;
}

} // namespace beyond_the_stars::detail
