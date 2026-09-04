#ifndef BTS_GROUND_QUERY_TILE_POLYGONS_H
#define BTS_GROUND_QUERY_TILE_POLYGONS_H

#include "ground_query_bounds.h"

/// Visits every ordinary polygon whose bounds overlap the query box.
///
/// Both navmesh bootstrap operations and public spatial queries use this traversal so BV-tree
/// pruning, fallback bounds checks and off-mesh exclusion cannot drift apart. Returning false from
/// the visitor stops traversal early.
template<class Visitor>
void btsGroundQueryVisitTilePolygons(const btsGroundQueryMeshTile* tile,
									 btsGroundQueryPolyRef base,
									 const float* queryMinimum,
									 const float* queryMaximum,
									 Visitor& visitor)
{
	if (tile->bvTree)
	{
		const btsGroundQueryBVNode* node = &tile->bvTree[0];
		const btsGroundQueryBVNode* end = &tile->bvTree[tile->header->bvNodeCount];
		unsigned short minimum[3], maximum[3];
		btsGroundQueryQuantizeTileBounds(tile, queryMinimum, queryMaximum, minimum, maximum);
		while (node < end)
		{
			const bool overlap =
				btsGroundQueryOverlapQuantBounds(minimum, maximum, node->bmin, node->bmax);
			const bool leaf = node->i >= 0;
			if (leaf && overlap)
			{
				const btsGroundQueryPolyRef reference =
					base | static_cast<btsGroundQueryPolyRef>(node->i);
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
		btsGroundQueryPoly* polygon = &tile->polys[index];
		if (polygon->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
			continue;
		const float* vertex = &tile->verts[polygon->verts[0] * 3];
		btsGroundQueryVcopy(minimum, vertex);
		btsGroundQueryVcopy(maximum, vertex);
		for (int vertexIndex = 1; vertexIndex < polygon->vertCount; ++vertexIndex)
		{
			vertex = &tile->verts[polygon->verts[vertexIndex] * 3];
			btsGroundQueryVmin(minimum, vertex);
			btsGroundQueryVmax(maximum, vertex);
		}
		if (btsGroundQueryOverlapBounds(queryMinimum, queryMaximum, minimum, maximum))
		{
			const btsGroundQueryPolyRef reference =
				base | static_cast<btsGroundQueryPolyRef>(index);
			if (!visitor(reference, polygon))
				return;
		}
	}
}

#endif // BTS_GROUND_QUERY_TILE_POLYGONS_H
