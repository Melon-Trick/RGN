#pragma once
#include <beyond_the_stars/engine/navigation_engine_settings.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars {
#if defined(BEYONDTHESTARS_HAS_GROUND)
/// Callback-local values; existing engine operations own validation and publication.
class NavigationGroundSetup final {
public:
    NavigationGroundSetup& maximumInspectionCells(std::size_t value) {
        value_.maximumInspectionCells = value;
        return *this;
    }
    NavigationGroundSetup& settings(GroundBuildSettings value) {
        value_ = std::move(value);
        return *this;
    }
    NavigationGroundSetup& cellSize(float value) {
        value_.cellSize = value;
        return *this;
    }
    NavigationGroundSetup& cellHeight(float value) {
        value_.cellHeight = value;
        return *this;
    }
    NavigationGroundSetup& maximumWalkableSlopeDegrees(float value) {
        value_.maximumWalkableSlopeDegrees = value;
        return *this;
    }
    NavigationGroundSetup& agentHeight(float value) {
        value_.agentHeight = value;
        return *this;
    }
    NavigationGroundSetup& agentRadius(float value) {
        value_.agentRadius = value;
        return *this;
    }
    NavigationGroundSetup& maximumClimb(float value) {
        value_.maximumClimb = value;
        return *this;
    }
    NavigationGroundSetup& maximumJumpRise(float value) {
        value_.maximumJumpRise = value;
        return *this;
    }
    NavigationGroundSetup& maximumJumpDistance(float value) {
        value_.maximumJumpDistance = value;
        return *this;
    }
    NavigationGroundSetup& maximumFallDistance(float value) {
        value_.maximumFallDistance = value;
        return *this;
    }
    NavigationGroundSetup& maximumEdgeLength(float value) {
        value_.maximumEdgeLength = value;
        return *this;
    }
    NavigationGroundSetup& maximumEdgeError(float value) {
        value_.maximumEdgeError = value;
        return *this;
    }
    NavigationGroundSetup& minimumRegionSize(int value) {
        value_.minimumRegionSize = value;
        return *this;
    }
    NavigationGroundSetup& mergedRegionSize(int value) {
        value_.mergedRegionSize = value;
        return *this;
    }
    NavigationGroundSetup& maximumVerticesPerPolygon(int value) {
        value_.maximumVerticesPerPolygon = value;
        return *this;
    }
    NavigationGroundSetup& detailSampleDistance(float value) {
        value_.detailSampleDistance = value;
        return *this;
    }
    NavigationGroundSetup& detailSampleMaximumError(float value) {
        value_.detailSampleMaximumError = value;
        return *this;
    }
    NavigationGroundSetup& spanMergeThreshold(int value) {
        value_.spanMergeThreshold = value;
        return *this;
    }
    NavigationGroundSetup& maximumTriangles(std::size_t value) {
        value_.maximumTriangles = value;
        return *this;
    }
    NavigationGroundSetup& maximumCellCount(std::size_t value) {
        value_.maximumCellCount = value;
        return *this;
    }
    NavigationGroundSetup& maximumPathPolygons(std::size_t value) {
        value_.maximumPathPolygons = value;
        return *this;
    }
    NavigationGroundSetup& maximumStraightPathPoints(std::size_t value) {
        value_.maximumStraightPathPoints = value;
        return *this;
    }
    NavigationGroundSetup& maximumGeneratedLinks(std::size_t value) {
        value_.maximumGeneratedLinks = value;
        return *this;
    }
    NavigationGroundSetup& candidateLinkOversampling(std::size_t value) {
        value_.candidateLinkOversampling = value;
        return *this;
    }
    NavigationGroundSetup& maximumCandidateLinks(std::size_t value) {
        value_.maximumCandidateLinks = value;
        return *this;
    }
    NavigationGroundSetup& maximumRejectedLinkDiagnostics(std::size_t value) {
        value_.maximumRejectedLinkDiagnostics = value;
        return *this;
    }
    NavigationGroundSetup& regionPartitioning(GroundRegionPartitioning value) {
        value_.regionPartitioning = value;
        return *this;
    }

private:
    friend class NavigationEngine;
    GroundBuildSettings value_{NavigationGroundSettings{}.buildSettings()};
};
#endif
} // namespace beyond_the_stars
