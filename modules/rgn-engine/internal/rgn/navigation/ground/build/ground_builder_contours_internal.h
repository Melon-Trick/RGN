#pragma once
#include "ground_builder.h"
#include "ground_builder_allocation.h"
/// Contour stages preserve area/portal vertices and propagate topology/allocation failures.
/// Ownership stays with the caller; scratch storage is proportional to contour complexity.
/// Tracing is bounded by four directed states per compact span. Simplification retains mandatory
/// portal/area vertices and the existing maxError/maxEdgeLen policy. Hole bridging checks every
/// candidate against the outline and remaining holes; failure aborts the enclosing transaction.
/// Scratch: O(spanCount + raw vertices + contour count); bridging retains its existing worst-case
/// candidate/edge intersection search (up to O(V^3) for V vertices across outlines and holes).
/// Regression oracle: rgn.ground-contours (area, long traces, allocation rollback),
/// complemented by ground-streaming for seams. Benchmark: ground-navigation/ground-streaming.
namespace rgnGroundBuildContoursInternal {
bool walkContour(int x,
                 int y,
                 int i,
                 const rgnGroundBuildCompactHeightfield& chf,
                 unsigned char* flags,
                 rgnGroundBuildTempVector<int>& points);
bool simplifyContour(rgnGroundBuildTempVector<int>& points,
                     rgnGroundBuildTempVector<int>& simplified,
                     float maxError,
                     int maxEdgeLen,
                     int buildFlags);
void removeDegenerateSegments(rgnGroundBuildTempVector<int>& simplified);
bool mergeHoles(rgnGroundBuildContext* ctx,
                const rgnGroundBuildCompactHeightfield& chf,
                rgnGroundBuildContourSet& cset);
} // namespace rgnGroundBuildContoursInternal
