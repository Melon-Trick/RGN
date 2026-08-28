#pragma once

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
#include <BeyondTheStars/Nav3D/Avoidance/Nav3DAvoidance.h>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
#include <BeyondTheStars/Nav3D/Ground/RecastNavigationProvider.h>
#endif

#include <BeyondTheStars/Nav3D/Nav3DBoundsVolume.h>
#include <BeyondTheStars/Nav3D/Nav3DData.h>
#include <BeyondTheStars/Nav3D/Nav3DDataChunk.h>
#include <BeyondTheStars/Nav3D/Nav3DDataGenerator.h>
#include <BeyondTheStars/Nav3D/Nav3DDynamicOcclusion.h>
#include <BeyondTheStars/Nav3D/Nav3DSettings.h>
#include <BeyondTheStars/Nav3D/Nav3DTypes.h>
#include <BeyondTheStars/Nav3D/Nav3DUtils.h>
#include <BeyondTheStars/Nav3D/Nav3DVolumeIDSystem.h>
#include <BeyondTheStars/Nav3D/Nav3DVolumeNavigationData.h>
#include <BeyondTheStars/Nav3D/Nav3DWorldSubsystem.h>
#include <BeyondTheStars/Nav3D/Navigation/Nav3DMovementController.h>
#include <BeyondTheStars/Nav3D/Navigation/Nav3DNavigationSystem.h>
#include <BeyondTheStars/Nav3D/Navigation/Nav3DNavigationTypes.h>
#include <BeyondTheStars/Nav3D/TriBoxOverlap.h>
#include <BeyondTheStars/Nav3D/VolumeRegionMatrix.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathLibrary.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathTest.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Dynamic/Nav3DDynamicReplanner.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Following/Nav3DPathFollower.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DAStar.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DLazyThetaStar.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathHeuristicCalculator.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathTraversalCostCalculator.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DQueryFilter.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DThetaStar.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Utils/Nav3DPathSmoothing.h>
#include <BeyondTheStars/Nav3D/Providers/INavigationProvider.h>
#include <BeyondTheStars/Nav3D/Providers/Nav3DMultiDomainPlanner.h>
#include <BeyondTheStars/Nav3D/Raycasting/Nav3DMultiChunkConeCaster.h>
#include <BeyondTheStars/Nav3D/Raycasting/Nav3DMultiChunkRaycaster.h>
#include <BeyondTheStars/Nav3D/Raycasting/Nav3DRaycaster.h>
#include <BeyondTheStars/Nav3D/Raycasting/Nav3DRaycasterTest.h>
#include <BeyondTheStars/Nav3D/Semantic/Nav3DSemantic.h>
#include <BeyondTheStars/Nav3D/Surface/SurfaceNavigationProvider.h>
#include <BeyondTheStars/Nav3D/Tactical/Nav3DTacticalDataConverter.h>
#include <BeyondTheStars/Nav3D/Tactical/Nav3DTacticalReasoning.h>
#include <BeyondTheStars/Nav3D/Tests/Nav3DTestVolume.h>
