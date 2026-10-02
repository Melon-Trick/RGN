#ifndef RGN_GROUND_QUERY_TILE_POLYGONS_H
#define RGN_GROUND_QUERY_TILE_POLYGONS_H

#include "ground_query_bounds.h"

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
	if (tile->bvTree)
	{
		const rgnGroundQueryBVNode* node = &tile->bvTree[0];
		const rgnGroundQueryBVNode* end = &tile->bvTree[tile->header->bvNodeCount];
		unsigned short minimum[3], maximum[3];
		rgnGroundQueryQuantizeTileBounds(tile, queryMinimum, queryMaximum, minimum, maximum);
		while (node < end)
		{
			const bool overlap =
				rgnGroundQueryOverlapQuantBounds(minimum, maximum, node->bmin, node->bmax);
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

	float minimum[3], maximum[3];
	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		rgnGroundQueryPoly* polygon = &tile->polys[index];
		if (polygon->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
			continue;
		const float* vertex = &tile->verts[polygon->verts[0] * 3];
		rgnGroundQueryVcopy(minimum, vertex);
		rgnGroundQueryVcopy(maximum, vertex);
		for (int vertexIndex = 1; vertexIndex < polygon->vertCount; ++vertexIndex)
		{
			vertex = &tile->verts[polygon->verts[vertexIndex] * 3];
			rgnGroundQueryVmin(minimum, vertex);
			rgnGroundQueryVmax(maximum, vertex);
		}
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
