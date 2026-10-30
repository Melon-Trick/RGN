#ifndef RGN_GROUND_QUERY_TILE_POLYGONS_H
#define RGN_GROUND_QUERY_TILE_POLYGONS_H

#include "ground_query_bounds.h"
#include "ground_query_common.h"
#include "ground_query_mesh.h"

/// Visits every ordinary polygon whose bounds overlap the query box.
///
/// Both navmesh bootstrap operations and public spatial queries use this traversal so BV-tree
/// pruning, fallback bounds checks and off-mesh exclusion cannot drift apart. Returning false from
/// the visitor stops traversal early.
template<class Visitor>
void rgnGroundQueryVisitTilePolygons(const rgnGroundQueryMeshTile* tile,
									 rgnGroundQueryPolyRef base,
									 const float* queryMinimum,
									 const float* queryMaximum,
									 Visitor& visitor)
{
	unsigned short quantizedMinimum[3]{}, quantizedMaximum[3]{};
	if (tile->bvTree && rgnGroundQueryTryQuantizeTileBounds(
			tile, queryMinimum, queryMaximum, quantizedMinimum, quantizedMaximum))
	{
		const rgnGroundQueryBVNode* node = &tile->bvTree[0];
		const rgnGroundQueryBVNode* end = &tile->bvTree[tile->header->bvNodeCount];
		while (node < end)
		{
			const bool overlap =
				rgnGroundQueryOverlapQuantBounds(quantizedMinimum, quantizedMaximum, node->bmin, node->bmax);
			const bool leaf = node->i >= 0;
			if (leaf && overlap)
			{
				const rgnGroundQueryPolyRef reference =
					base | static_cast<rgnGroundQueryPolyRef>(node->i);
				if (!visitor(reference, &tile->polys[node->i]))
					return;
			}
			node += overlap || leaf ? 1 : -node->i;
		}
		return;
	}

	// A missing tree or unencodable projection envelope uses the same exact bounds
	// traversal. For P polygons and at most V coarse+detail vertices: O(P*V) checks, O(1)
	// auxiliary space, no retained memory or allocation here. Visitor/callback work
	// and its allocation/reclamation costs are excluded; visitor refusal still stops
	// immediately. Representable BV traversal, ordering and pruning are unchanged.
	float minimum[3], maximum[3];
	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		rgnGroundQueryPoly* polygon = &tile->polys[index];
		if (polygon->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
			continue;
		rgnGroundQueryPolygonBounds(tile, index, minimum, maximum);
		if (rgnGroundQueryOverlapBounds(queryMinimum, queryMaximum, minimum, maximum))
		{
			const rgnGroundQueryPolyRef reference =
				base | static_cast<rgnGroundQueryPolyRef>(index);
			if (!visitor(reference, polygon))
				return;
		}
	}
}

#endif // RGN_GROUND_QUERY_TILE_POLYGONS_H
