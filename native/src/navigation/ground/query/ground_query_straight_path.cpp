//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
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

btsGroundQueryStatus btsGroundQueryNavMeshQuery::appendVertex(const float* pos, const unsigned char flags, const btsGroundQueryPolyRef ref,
									  float* straightPath, unsigned char* straightPathFlags, btsGroundQueryPolyRef* straightPathRefs,
									  int* straightPathCount, const int maxStraightPath) const
{
	if ((*straightPathCount) > 0 && btsGroundQueryVequal(btsGroundQueryTupleAt(straightPath, (*straightPathCount) - 1, 3), pos))
	{
		// The vertices are equal, update flags and poly.
		if (straightPathFlags)
			straightPathFlags[(*straightPathCount)-1] = flags;
		if (straightPathRefs)
			straightPathRefs[(*straightPathCount)-1] = ref;
	}
	else
	{
		// Append new vertex.
		btsGroundQueryVcopy(btsGroundQueryTupleAt(straightPath, *straightPathCount, 3), pos);
		if (straightPathFlags)
			straightPathFlags[(*straightPathCount)] = flags;
		if (straightPathRefs)
			straightPathRefs[(*straightPathCount)] = ref;
		(*straightPathCount)++;

		// If there is no space to append more vertices, return.
		if ((*straightPathCount) >= maxStraightPath)
		{
			return BTS_GROUND_QUERY_SUCCESS | BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
		}

		// If reached end of path, return.
		if (flags == BTS_GROUND_QUERY_STRAIGHTPATH_END)
		{
			return BTS_GROUND_QUERY_SUCCESS;
		}
	}
	return BTS_GROUND_QUERY_IN_PROGRESS;
}

btsGroundQueryStatus btsGroundQueryNavMeshQuery::appendPortals(const int startIdx, const int endIdx, const float* endPos, const btsGroundQueryPolyRef* path,
									  float* straightPath, unsigned char* straightPathFlags, btsGroundQueryPolyRef* straightPathRefs,
									  int* straightPathCount, const int maxStraightPath, const int options) const
{
	const float* startPos = btsGroundQueryTupleAt(straightPath, *straightPathCount - 1, 3);
	// Append or update last vertex
	btsGroundQueryStatus stat = 0;
	for (int i = startIdx; i < endIdx; i++)
	{
		// Calculate portal
		const btsGroundQueryPolyRef from = path[i];
		const btsGroundQueryMeshTile* fromTile = nullptr;
		const btsGroundQueryPoly* fromPoly = nullptr;
		if (btsGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(from, &fromTile, &fromPoly)))
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

		const btsGroundQueryPolyRef to = path[i+1];
		const btsGroundQueryMeshTile* toTile = nullptr;
		const btsGroundQueryPoly* toPoly = nullptr;
		if (btsGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(to, &toTile, &toPoly)))
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

		float left[3], right[3];
		if (btsGroundQueryStatusFailed(getPortalPoints(from, fromPoly, fromTile, to, toPoly, toTile, left, right)))
			break;

		// Point portals of selected off-mesh links have no 2-D segment intersection.
		// Emit both ends explicitly, including collinear actions and default (no crossings) mode.
		if (fromPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
			|| toPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION) {
			const unsigned char flags = toPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
				? BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION : 0;
			stat = appendVertex(left, flags, to, straightPath, straightPathFlags, straightPathRefs,
								straightPathCount, maxStraightPath);
			if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
				return stat;
			continue;
		}
		if (!(options & (BTS_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS | BTS_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS)))
			continue;
		if (options & BTS_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS)
		{
			// Skip intersection if only area crossings are requested.
			if (fromPoly->getArea() == toPoly->getArea())
				continue;
		}

		// Append intersection
		float s = 0.0F;
		float t = 0.0F;
		if (btsGroundQueryIntersectSegSeg2D(startPos, endPos, left, right, s, t))
		{
			float pt[3];
			btsGroundQueryVlerp(pt, left,right, t);

			stat = appendVertex(pt, 0, path[i+1],
								straightPath, straightPathFlags, straightPathRefs,
								straightPathCount, maxStraightPath);
			if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
				return stat;
		}
	}
	return BTS_GROUND_QUERY_IN_PROGRESS;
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
btsGroundQueryStatus btsGroundQueryNavMeshQuery::findStraightPath(const float* startPos, const float* endPos,
										  const btsGroundQueryPolyRef* path, const int pathSize,
										  float* straightPath, unsigned char* straightPathFlags, btsGroundQueryPolyRef* straightPathRefs,
										  int* straightPathCount, const int maxStraightPath, const int options) const
{
	btsGroundQueryAssert(m_nav);

	if (!straightPathCount)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*straightPathCount = 0;

	if (!startPos || !btsGroundQueryVisfinite(startPos) ||
		!endPos || !btsGroundQueryVisfinite(endPos) ||
		!path || pathSize <= 0 || !path[0] || !straightPath ||
		maxStraightPath <= 0)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	btsGroundQueryStatus stat = 0;

	// Clamp both endpoints to their corridor boundary here. The straight-path contract accepts
	// positions near the first/last polygon, and centralizing the clamp prevents every caller from
	// applying a subtly different tolerance before funnel construction.
	float closestStartPos[3];
	if (btsGroundQueryStatusFailed(closestPointOnPolyBoundary(path[0], startPos, closestStartPos)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	float closestEndPos[3];
	if (btsGroundQueryStatusFailed(closestPointOnPolyBoundary(path[pathSize-1], endPos, closestEndPos)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// Add start point.
	stat = appendVertex(closestStartPos, BTS_GROUND_QUERY_STRAIGHTPATH_START, path[0],
						straightPath, straightPathFlags, straightPathRefs,
						straightPathCount, maxStraightPath);
	if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
		return stat;

	if (pathSize > 1)
	{
		float portalApex[3], portalLeft[3], portalRight[3];
		btsGroundQueryVcopy(portalApex, closestStartPos);
		btsGroundQueryVcopy(portalLeft, portalApex);
		btsGroundQueryVcopy(portalRight, portalApex);
		int apexIndex = 0;
		int leftIndex = 0;
		int rightIndex = 0;

		unsigned char leftPolyType = 0;
		unsigned char rightPolyType = 0;

		btsGroundQueryPolyRef leftPolyRef = path[0];
		btsGroundQueryPolyRef rightPolyRef = path[0];

		for (int i = 0; i < pathSize; ++i)
		{
			float left[3], right[3];
			unsigned char toType = 0;

			if (i+1 < pathSize)
			{
				unsigned char fromType = 0; // fromType is ignored.

				// Next portal.
				if (btsGroundQueryStatusFailed(getPortalPoints(path[i], path[i+1], left, right, fromType, toType)))
				{
					// Failed to get portal points, in practice this means that path[i+1] is invalid polygon.
					// Clamp the end point to path[i], and return the path so far.

					if (btsGroundQueryStatusFailed(closestPointOnPolyBoundary(path[i], endPos, closestEndPos)))
					{
						// This should only happen when the first polygon is invalid.
						return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
					}

					// Apeend portals along the current straight path segment.
					// Selected actions must be emitted even without ordinary polygon crossings.
					{
						// Ignore status return value as we're just about to return anyway.
						appendPortals(apexIndex, i, closestEndPos, path,
											 straightPath, straightPathFlags, straightPathRefs,
											 straightPathCount, maxStraightPath, options);
					}

					// Ignore status return value as we're just about to return anyway.
					appendVertex(closestEndPos, 0, path[i],
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);

					return BTS_GROUND_QUERY_SUCCESS | BTS_GROUND_QUERY_PARTIAL_RESULT | ((*straightPathCount >= maxStraightPath) ? BTS_GROUND_QUERY_BUFFER_TOO_SMALL : 0);
				}

				// If starting really close the portal, advance.
				if (i == 0)
				{
					float t = 0.0F;
					if (btsGroundQueryDistancePtSegSqr2D(portalApex, left, right, t) < btsGroundQuerySqr(0.001f))
						continue;
				}
			}
			else
			{
				// End of the path.
				btsGroundQueryVcopy(left, closestEndPos);
				btsGroundQueryVcopy(right, closestEndPos);

				toType = BTS_GROUND_QUERY_POLYTYPE_GROUND;
			}

			// Right vertex.
			if (btsGroundQueryTriArea2D(portalApex, portalRight, right) <= 0.0f)
			{
				if (btsGroundQueryVequal(portalApex, portalRight) || btsGroundQueryTriArea2D(portalApex, portalLeft, right) > 0.0f)
				{
					btsGroundQueryVcopy(portalRight, right);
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
						if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
							return stat;
					}

					btsGroundQueryVcopy(portalApex, portalLeft);
					apexIndex = leftIndex;

					unsigned char flags = 0;
					if (!leftPolyRef)
						flags = BTS_GROUND_QUERY_STRAIGHTPATH_END;
					else if (leftPolyType == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
						flags = BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION;
					btsGroundQueryPolyRef ref = leftPolyRef;

					// Append or update vertex
					stat = appendVertex(portalApex, flags, ref,
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);
					if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
						return stat;

					btsGroundQueryVcopy(portalLeft, portalApex);
					btsGroundQueryVcopy(portalRight, portalApex);
					leftIndex = apexIndex;
					rightIndex = apexIndex;

					// Restart
					i = apexIndex;

					continue;
				}
			}

			// Left vertex.
			if (btsGroundQueryTriArea2D(portalApex, portalLeft, left) >= 0.0f)
			{
				if (btsGroundQueryVequal(portalApex, portalLeft) || btsGroundQueryTriArea2D(portalApex, portalRight, left) < 0.0f)
				{
					btsGroundQueryVcopy(portalLeft, left);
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
						if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
							return stat;
					}

					btsGroundQueryVcopy(portalApex, portalRight);
					apexIndex = rightIndex;

					unsigned char flags = 0;
					if (!rightPolyRef)
						flags = BTS_GROUND_QUERY_STRAIGHTPATH_END;
					else if (rightPolyType == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
						flags = BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION;
					btsGroundQueryPolyRef ref = rightPolyRef;

					// Append or update vertex
					stat = appendVertex(portalApex, flags, ref,
										straightPath, straightPathFlags, straightPathRefs,
										straightPathCount, maxStraightPath);
					if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
						return stat;

					btsGroundQueryVcopy(portalLeft, portalApex);
					btsGroundQueryVcopy(portalRight, portalApex);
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
			if (stat != BTS_GROUND_QUERY_IN_PROGRESS)
				return stat;
		}
	}

	// Ignore status return value as we're just about to return anyway.
	appendVertex(closestEndPos, BTS_GROUND_QUERY_STRAIGHTPATH_END, 0,
						straightPath, straightPathFlags, straightPathRefs,
						straightPathCount, maxStraightPath);

	return BTS_GROUND_QUERY_SUCCESS | ((*straightPathCount >= maxStraightPath) ? BTS_GROUND_QUERY_BUFFER_TOO_SMALL : 0);
}
