#pragma once

#include "ground_builder.h"

/// Adds one validated voxel span without logging or timing overhead.
/// Callers must provide in-bounds column coordinates and a non-empty height range.
bool rgnGroundBuildAddSpanUnchecked(rgnGroundBuildHeightfield& heightfield,
	int x,
	int z,
	unsigned short minimumHeight,
	unsigned short maximumHeight,
	unsigned char area,
	int mergeThreshold);
