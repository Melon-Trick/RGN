#pragma once

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
#include <BeyondTheStars/Navigation/Avoidance/ContextSteering.h>
#include <BeyondTheStars/Navigation/Avoidance/LocalAvoidance.h>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
#include <BeyondTheStars/Navigation/Ground/GroundNavigationProvider.h>
#endif

#include <BeyondTheStars/Navigation/NavigationBoundsVolume.h>
#include <BeyondTheStars/Navigation/NavigationData.h>
#include <BeyondTheStars/Navigation/NavigationDataChunk.h>
#include <BeyondTheStars/Navigation/NavigationDataGenerator.h>
#include <BeyondTheStars/Navigation/NavigationDynamicOcclusion.h>
#include <BeyondTheStars/Navigation/NavigationSettings.h>
#include <BeyondTheStars/Navigation/NavigationTypes.h>
#include <BeyondTheStars/Navigation/NavigationUtils.h>
#include <BeyondTheStars/Navigation/NavigationVolumeIDSystem.h>
#include <BeyondTheStars/Navigation/NavigationVolumeNavigationData.h>
#include <BeyondTheStars/Navigation/Runtime/VolumeRegistry.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationSnapshot.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationQueryScheduler.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationStreamingSystem.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationWorldArchive.h>
#include <BeyondTheStars/Navigation/Runtime/MovementController.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationConnectivityGraph.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationDiagnostics.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationModifierSystem.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationNavigator.h>
#include <BeyondTheStars/Navigation/Runtime/UnifiedNavigationSystem.h>
#include <BeyondTheStars/Navigation/Runtime/AgentProfile.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationActionSystem.h>
#include <BeyondTheStars/Navigation/TriBoxOverlap.h>
#include <BeyondTheStars/Navigation/VolumeRegionMatrix.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathLibrary.h>
#include <BeyondTheStars/Navigation/Pathfinding/Dynamic/NavigationDynamicReplanner.h>
#include <BeyondTheStars/Navigation/Pathfinding/Following/NavigationPathFollower.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationAStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationLazyThetaStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationKinematicAStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationThetaStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathSmoothing.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>
#include <BeyondTheStars/Navigation/Providers/INavigationProvider.h>
#include <BeyondTheStars/Navigation/Providers/MultiDomainPlanner.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationMultiChunkConeCaster.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationMultiChunkRaycaster.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycaster.h>
#include <BeyondTheStars/Navigation/Semantic/NavigationSemantic.h>
#include <BeyondTheStars/Navigation/Surface/SurfaceNavigationProvider.h>
#include <BeyondTheStars/Navigation/Tactical/NavigationTacticalDataConverter.h>
#include <BeyondTheStars/Navigation/Tactical/NavigationTacticalReasoning.h>
