//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_assertions.h"
#include "ground_query_common.h"
#include "ground_query_status.h"

#include <algorithm>

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::appendVertex(const float* pos, const unsigned char flags, const rgnGroundQueryPolyRef ref,
									  float* straightPath, unsigned char* straightPathFlags, rgnGroundQueryPolyRef* straightPathRefs,
									  int* straightPathCount, const int maxStraightPath) const
{
	// A full buffer is not necessarily an incomplete path: an equal next vertex
	// can still merge, and a terminal vertex may occupy the last available slot.
	// Refuse only a distinct vertex that would exceed caller-owned storage, before
	// touching any output. Only identical coordinate triplets share an output slot.
	// A portal intersection can round close to a mandatory funnel corner without
	// being that corner. Merging by distance retains the old coordinates while
	// assigning the corner's flags/reference: its next chord can leave the surface.
	// Preserve every distinct anchor, including close terminal/action positions;
	// truly coincident endpoints keep the existing flag/reference update semantics.
	// Three scalar equalities cost O(1) time/auxiliary space per emission, with no
	// allocation, callback or retention. More distinct anchors consume actual slots;
	// capacity exhaustion is reported before any out-of-range output is touched.
	// A full buffer can require further existing funnel/portal traversal to decide
	// whether the next output merges or needs another slot. That traversal cost is
	// separate from this emission contract; capacity and caller work budgets do not grow.
	// This is a correctness fix, not a claimed CPU/asymptotic optimization.
	if ((*straightPathCount) > 0 && std::equal(pos, pos + 3, rgnGroundQueryTupleAt(straightPath, (*straightPathCount) - 1, 3)))
	{
		// The vertices are equal, update flags and poly.
		if (straightPathFlags)
			straightPathFlags[(*straightPathCount)-1] = flags;
		if (straightPathRefs)
			straightPathRefs[(*straightPathCount)-1] = ref;
	}
	else
	{
		if ((*straightPathCount) >= maxStraightPath)
			return RGN_GROUND_QUERY_SUCCESS | RGN_GROUND_QUERY_BUFFER_TOO_SMALL;
		// Append new vertex.
		rgnGroundQueryVcopy(rgnGroundQueryTupleAt(straightPath, *straightPathCount, 3), pos);
		if (straightPathFlags)
			straightPathFlags[(*straightPathCount)] = flags;
		if (straightPathRefs)
			straightPathRefs[(*straightPathCount)] = ref;
		(*straightPathCount)++;

	}
	if (flags == RGN_GROUND_QUERY_STRAIGHTPATH_END)
		return RGN_GROUND_QUERY_SUCCESS;
	return RGN_GROUND_QUERY_IN_PROGRESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::appendPortals(const int startIdx, const int endIdx, const float* endPos, const rgnGroundQueryPolyRef* path,
									  float* straightPath, unsigned char* straightPathFlags, rgnGroundQueryPolyRef* straightPathRefs,
									  int* straightPathCount, const int maxStraightPath, const int options) const
{
	const float* startPos = rgnGroundQueryTupleAt(straightPath, *straightPathCount - 1, 3);
	// Append or update last vertex
	rgnGroundQueryStatus stat = 0;
	for (int i = startIdx; i < endIdx; i++)
	{
		// Calculate portal
		const rgnGroundQueryPolyRef from = path[i];
		const rgnGroundQueryMeshTile* fromTile = nullptr;
		const rgnGroundQueryPoly* fromPoly = nullptr;
		if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(from, &fromTile, &fromPoly)))
			return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

		const rgnGroundQueryPolyRef to = path[i+1];
		const rgnGroundQueryMeshTile* toTile = nullptr;
		const rgnGroundQueryPoly* toPoly = nullptr;
		if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(to, &toTile, &toPoly)))
			return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

		float left[3], right[3];
		if (rgnGroundQueryStatusFailed(getPortalPoints(from, fromPoly, fromTile, to, toPoly, toTile, left, right)))
			break;

		// Point portals of selected off-mesh links have no 2-D segment intersection.
		// Emit both ends explicitly, including collinear actions and default (no crossings) mode.
		if (fromPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
			|| toPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION) {
			const unsigned char flags = toPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
				? RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION : 0;
			stat = appendVertex(left, flags, to, straightPath, straightPathFlags, straightPathRefs,
								straightPathCount, maxStraightPath);
			if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
				return stat;
			continue;
		}
		if (!(options & (RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS | RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS)))
			continue;
		if (options & RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS)
		{
			// Skip intersection if only area crossings are requested.
			if (fromPoly->getArea() == toPoly->getArea())
				continue;
		}

		// Append intersection
		float s = 0.0F;
		float t = 0.0F;
		if (rgnGroundQueryIntersectSegSeg2D(startPos, endPos, left, right, s, t))
		{
			float pt[3];
			rgnGroundQueryVlerp(pt, left,right, t);

			stat = appendVertex(pt, 0, path[i+1],
								straightPath, straightPathFlags, straightPathRefs,
								straightPathCount, maxStraightPath);
			if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
				return stat;
		}
	}
	return RGN_GROUND_QUERY_IN_PROGRESS;
}

/// @par
///
/// This method peforms what is often called 'string pulling'.
///
/// The start position is clamped to the first polygon in the path, and the
/// end position is clamped to the last. So the start and end positions should
/// normally be within or very near the first and last polygons respectively.
///
/// The returned polygon references represent the reference id of the polygon
/// that is entered at the associated path position. The reference id associated
/// with the end point will always be zero.  This allows, for example, matching
/// off-mesh link points to their representative polygons.
///
/// If the provided result buffers are too small for the entire result set,
/// they will be filled as far as possible from the start toward the end
/// position.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findStraightPath(const float* startPos, const float* endPos,
										  const rgnGroundQueryPolyRef* path, const int pathSize,
										  float* straightPath, unsigned char* straightPathFlags, rgnGroundQueryPolyRef* straightPathRefs,
										  int* straightPathCount, const int maxStraightPath, const int options) const
{
	rgnGroundQueryAssert(m_nav);

	if (!straightPathCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*straightPathCount = 0;

	if (!startPos || !rgnGroundQueryVisfinite(startPos) ||
		!endPos || !rgnGroundQueryVisfinite(endPos) ||
		!path || pathSize <= 0 || !path[0] || !straightPath ||
		maxStraightPath <= 0)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	rgnGroundQueryStatus stat = 0;

	// Clamp both endpoints to their corridor boundary here. The straight-path contract accepts
	// positions near the first/last polygon, and centralizing the clamp prevents every caller from
	// applying a subtly different tolerance before funnel construction.
	float closestStartPos[3];
	if (rgnGroundQueryStatusFailed(closestPointOnPolyBoundary(path[0], startPos, closestStartPos)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	float closestEndPos[3];
	if (rgnGroundQueryStatusFailed(closestPointOnPolyBoundary(path[pathSize-1], endPos, closestEndPos)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// Add start point.
	stat = appendVertex(closestStartPos, RGN_GROUND_QUERY_STRAIGHTPATH_START, path[0],
						straightPath, straightPathFlags, straightPathRefs,
						straightPathCount, maxStraightPath);
	if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
		return stat;

	if (pathSize > 1)
	{
		float portalApex[3], portalLeft[3], portalRight[3];
		rgnGroundQueryVcopy(portalApex, closestStartPos);
		rgnGroundQueryVcopy(portalLeft, portalApex);
		rgnGroundQueryVcopy(portalRight, portalApex);
		int apexIndex = 0;
		int leftIndex = 0;
		int rightIndex = 0;

		unsigned char leftPolyType = 0;
		unsigned char rightPolyType = 0;

		rgnGroundQueryPolyRef leftPolyRef = path[0];
		rgnGroundQueryPolyRef rightPolyRef = path[0];

		for (int i = 0; i < pathSize; ++i)
		{
			float left[3], right[3];
			unsigned char toType = 0;

			if (i+1 < pathSize)
			{
				unsigned char fromType = 0; // fromType is ignored.

				// Next portal.
				if (rgnGroundQueryStatusFailed(getPortalPoints(path[i], path[i+1], left, right, fromType, toType)))
				{
					// Failed to get portal points, in practice this means that path[i+1] is invalid polygon.
					// Clamp the end point to path[i], and return the path so far.

					if (rgnGroundQueryStatusFailed(closestPointOnPolyBoundary(path[i], endPos, closestEndPos)))
					{
						// This should only happen when the first polygon is invalid.
						return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
					}

					// Append portals along the current straight path segment.
					// Selected actions must be emitted even without ordinary polygon crossings.
					const auto portalStatus = appendPortals(apexIndex, i, closestEndPos, path,
											 straightPath, straightPathFlags, straightPathRefs,
											 straightPathCount, maxStraightPath, options);

					const auto endpointStatus = appendVertex(closestEndPos, 0, path[i],
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);

					// Partial remains a refusal for the public extraction owner. Report
					// actual omitted output, not equality between occupancy and capacity.
					return RGN_GROUND_QUERY_SUCCESS | RGN_GROUND_QUERY_PARTIAL_RESULT
						| ((portalStatus | endpointStatus) & RGN_GROUND_QUERY_BUFFER_TOO_SMALL);
				}

				// If starting really close the portal, advance.
				if (i == 0)
				{
					float t = 0.0F;
					if (rgnGroundQueryDistancePtSegSqr2D(portalApex, left, right, t) < rgnGroundQuerySqr(0.001f))
						continue;
				}
			}
			else
			{
				// End of the path.
				rgnGroundQueryVcopy(left, closestEndPos);
				rgnGroundQueryVcopy(right, closestEndPos);

				toType = RGN_GROUND_QUERY_POLYTYPE_GROUND;
			}

			// Right vertex.
			if (rgnGroundQueryTriArea2D(portalApex, portalRight, right) <= 0.0f)
			{
				if (rgnGroundQueryVequal(portalApex, portalRight) || rgnGroundQueryTriArea2D(portalApex, portalLeft, right) > 0.0f)
				{
					rgnGroundQueryVcopy(portalRight, right);
					rightPolyRef = (i+1 < pathSize) ? path[i+1] : 0;
					rightPolyType = toType;
					rightIndex = i;
				}
				else
				{
					// Append portals along the current straight path segment.
					// Selected actions must be emitted even without ordinary polygon crossings.
					{
						stat = appendPortals(apexIndex, leftIndex, portalLeft, path,
											 straightPath, straightPathFlags, straightPathRefs,
											 straightPathCount, maxStraightPath, options);
						if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
							return stat;
					}

					rgnGroundQueryVcopy(portalApex, portalLeft);
					apexIndex = leftIndex;

					unsigned char flags = 0;
					if (!leftPolyRef)
						flags = RGN_GROUND_QUERY_STRAIGHTPATH_END;
					else if (leftPolyType == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
						flags = RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION;
					rgnGroundQueryPolyRef ref = leftPolyRef;

					// Append or update vertex
					stat = appendVertex(portalApex, flags, ref,
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);
					if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
						return stat;

					rgnGroundQueryVcopy(portalLeft, portalApex);
					rgnGroundQueryVcopy(portalRight, portalApex);
					leftIndex = apexIndex;
					rightIndex = apexIndex;

					// Restart
					i = apexIndex;

					continue;
				}
			}

			// Left vertex.
			if (rgnGroundQueryTriArea2D(portalApex, portalLeft, left) >= 0.0f)
			{
				if (rgnGroundQueryVequal(portalApex, portalLeft) || rgnGroundQueryTriArea2D(portalApex, portalRight, left) < 0.0f)
				{
					rgnGroundQueryVcopy(portalLeft, left);
					leftPolyRef = (i+1 < pathSize) ? path[i+1] : 0;
					leftPolyType = toType;
					leftIndex = i;
				}
				else
				{
					// Append portals along the current straight path segment.
					// Selected actions must be emitted even without ordinary polygon crossings.
					{
						stat = appendPortals(apexIndex, rightIndex, portalRight, path,
											 straightPath, straightPathFlags, straightPathRefs,
											 straightPathCount, maxStraightPath, options);
						if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
							return stat;
					}

					rgnGroundQueryVcopy(portalApex, portalRight);
					apexIndex = rightIndex;

					unsigned char flags = 0;
					if (!rightPolyRef)
						flags = RGN_GROUND_QUERY_STRAIGHTPATH_END;
					else if (rightPolyType == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
						flags = RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION;
					rgnGroundQueryPolyRef ref = rightPolyRef;

					// Append or update vertex
					stat = appendVertex(portalApex, flags, ref,
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);
					if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
						return stat;

					rgnGroundQueryVcopy(portalLeft, portalApex);
					rgnGroundQueryVcopy(portalRight, portalApex);
					leftIndex = apexIndex;
					rightIndex = apexIndex;

					// Restart
					i = apexIndex;

					continue;
				}
			}
		}

		// Append portals along the current straight path segment.
		// Selected actions must be emitted even without ordinary polygon crossings.
		{
			stat = appendPortals(apexIndex, pathSize-1, closestEndPos, path,
								 straightPath, straightPathFlags, straightPathRefs,
								 straightPathCount, maxStraightPath, options);
			if (stat != RGN_GROUND_QUERY_IN_PROGRESS)
				return stat;
		}
	}

	// Preserve the terminal emission's exact completion or actual truncation.
	return appendVertex(closestEndPos, RGN_GROUND_QUERY_STRAIGHTPATH_END, 0,
						straightPath, straightPathFlags, straightPathRefs,
						straightPathCount, maxStraightPath);
}
