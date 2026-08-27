#pragma once

// Single supported entry point for the BeyondTheStars navigation API.
#include <BeyondTheStars/Nav3D/Nav3DTypes.h>
#include <BeyondTheStars/Nav3D/TriBoxOverlap.h>
#include <BeyondTheStars/Nav3D/VolumeRegionMatrix.h>
#include <BeyondTheStars/Nav3D/Nav3DData.h>
#include <BeyondTheStars/Nav3D/Nav3DDataChunk.h>
#include <BeyondTheStars/Nav3D/Nav3DDataGenerator.h>
#include <BeyondTheStars/Nav3D/Nav3DDynamicOcclusion.h>
#include <BeyondTheStars/Nav3D/Nav3DSettings.h>
#include <BeyondTheStars/Nav3D/Nav3DUtils.h>
#include <BeyondTheStars/Nav3D/Nav3DVolumeIDSystem.h>
#include <BeyondTheStars/Nav3D/Nav3DVolumeNavigationData.h>
#include <beyond_the_stars/raycast.hpp>
#include <beyond_the_stars/pathfinding.hpp>
#include <beyond_the_stars/tactical.hpp>
#include <beyond_the_stars/navigation.hpp>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
#include <beyond_the_stars/avoidance.hpp>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
#include <beyond_the_stars/ground.hpp>
#endif
