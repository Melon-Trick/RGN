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
/// Regression oracle: beyond-the-stars.ground-contours (area, long traces, allocation rollback),
/// complemented by ground-streaming for seams. Benchmark: ground-navigation/ground-streaming.
namespace btsGroundBuildContoursInternal {
bool walkContour(int x,
                 int y,
                 int i,
                 const btsGroundBuildCompactHeightfield& chf,
                 unsigned char* flags,
                 btsGroundBuildTempVector<int>& points);
bool simplifyContour(btsGroundBuildTempVector<int>& points,
                     btsGroundBuildTempVector<int>& simplified,
                     float maxError,
                     int maxEdgeLen,
                     int buildFlags);
void removeDegenerateSegments(btsGroundBuildTempVector<int>& simplified);
bool mergeHoles(btsGroundBuildContext* ctx,
                const btsGroundBuildCompactHeightfield& chf,
                btsGroundBuildContourSet& cset);
} // namespace btsGroundBuildContoursInternal
