#ifndef BTS_GROUND_QUERY_BOUNDS_H
#define BTS_GROUND_QUERY_BOUNDS_H

#include "ground_query_common.h"
#include "ground_query_mesh.h"

inline void btsGroundQueryQuantizeTileBounds(const btsGroundQueryMeshTile* tile,
											 const float* queryMinimum,
											 const float* queryMaximum,
											 unsigned short* minimum,
											 unsigned short* maximum)
{
	const float* tileMinimum = tile->header->bmin;
	const float* tileMaximum = tile->header->bmax;
	const float factor = tile->header->bvQuantFactor;
	for (int axis = 0; axis < 3; ++axis)
	{
		const float clippedMinimum =
			btsGroundQueryClamp(queryMinimum[axis], tileMinimum[axis], tileMaximum[axis])
			- tileMinimum[axis];
		const float clippedMaximum =
			btsGroundQueryClamp(queryMaximum[axis], tileMinimum[axis], tileMaximum[axis])
			- tileMinimum[axis];
		minimum[axis] = static_cast<unsigned short>(factor * clippedMinimum) & 0xfffe;
		maximum[axis] = static_cast<unsigned short>(factor * clippedMaximum + 1) | 1;
	}
}

#endif // BTS_GROUND_QUERY_BOUNDS_H
