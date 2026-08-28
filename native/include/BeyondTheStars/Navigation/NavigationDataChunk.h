#pragma once

// Transitional names. New code uses Streaming/NavigationChunk.h.
#include <BeyondTheStars/Navigation/Streaming/NavigationChunk.h>

namespace beyond_the_stars {

using NavigationEdgeVoxel = ChunkBoundaryVoxel;
using DataChunkLimits = NavigationChunkLimits;
using NavigationDataChunk = NavigationChunk;

} // namespace beyond_the_stars
