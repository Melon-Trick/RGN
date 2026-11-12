// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stddef.h>
#include <stdio.h>

int main(void) {
    printf("%u %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           (unsigned)rgnAbiCurrent,
           sizeof(RgnNavigationProfileOptions),
           _Alignof(RgnNavigationProfileOptions),
           offsetof(RgnNavigationProfileOptions, configuration),
           sizeof(RgnNavigationSections),
           _Alignof(RgnNavigationSections),
           offsetof(RgnNavigationSections, steeringRecipe),
           sizeof(RgnNavigationProfileSections),
           _Alignof(RgnNavigationProfileSections),
           offsetof(RgnNavigationProfileSections, maximumKeyBytes),
           offsetof(RgnNavigationProfileSections, maximumFollowingCandidates),
           offsetof(RgnNavigationProfileSections, maximumFollowingBytes),
           sizeof(RgnNavigationSectionInfo),
           _Alignof(RgnNavigationSectionInfo),
           offsetof(RgnNavigationSectionInfo, steeringRecipe));
#define COMPOSITION_LAYOUT(type, field)                                                            \
    printf("%s %zu %zu %zu\n", #type, sizeof(type), _Alignof(type), offsetof(type, field))
    printf("RgnMovementWorldHost %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementWorldHost),
           _Alignof(RgnMovementWorldHost),
           offsetof(RgnMovementWorldHost, user),
           offsetof(RgnMovementWorldHost, read),
           offsetof(RgnMovementWorldHost, validate),
           offsetof(RgnMovementWorldHost, pose));
    printf("RgnMovementPreparationInput %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementPreparationInput),
           _Alignof(RgnMovementPreparationInput),
           offsetof(RgnMovementPreparationInput, model),
           offsetof(RgnMovementPreparationInput, request),
           offsetof(RgnMovementPreparationInput, positionError),
           offsetof(RgnMovementPreparationInput, velocityError),
           offsetof(RgnMovementPreparationInput, work),
           offsetof(RgnMovementPreparationInput, scratchBytes),
           offsetof(RgnMovementPreparationInput, maximumHandleBytes));
    printf("RgnMovementPreparationReport %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementPreparationReport),
           _Alignof(RgnMovementPreparationReport),
           offsetof(RgnMovementPreparationReport, candidate),
           offsetof(RgnMovementPreparationReport, bodyCheck),
           offsetof(RgnMovementPreparationReport, work),
           offsetof(RgnMovementPreparationReport, peakBytes),
           offsetof(RgnMovementPreparationReport, handleBytes),
           offsetof(RgnMovementPreparationReport, detail),
           offsetof(RgnMovementPreparationReport, refusal),
           offsetof(RgnMovementPreparationReport, hasCandidate),
           offsetof(RgnMovementPreparationReport, reserved));
    printf("RgnMovementSamplingReport %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementSamplingReport),
           _Alignof(RgnMovementSamplingReport),
           offsetof(RgnMovementSamplingReport, sample),
           offsetof(RgnMovementSamplingReport, work),
           offsetof(RgnMovementSamplingReport, peakBytes),
           offsetof(RgnMovementSamplingReport, detail),
           offsetof(RgnMovementSamplingReport, hasSample));
    printf(
        "RgnMovementSequenceInput %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
        sizeof(RgnMovementSequenceInput),
        _Alignof(RgnMovementSequenceInput),
        offsetof(RgnMovementSequenceInput, world),
        offsetof(RgnMovementSequenceInput, request),
        offsetof(RgnMovementSequenceInput, initial),
        offsetof(RgnMovementSequenceInput, terminal),
        offsetof(RgnMovementSequenceInput, gravity),
        offsetof(RgnMovementSequenceInput, body),
        offsetof(RgnMovementSequenceInput, positionError),
        offsetof(RgnMovementSequenceInput, velocityError),
        offsetof(RgnMovementSequenceInput, timeError),
        offsetof(RgnMovementSequenceInput, maximumStep),
        offsetof(RgnMovementSequenceInput, work),
        offsetof(RgnMovementSequenceInput, conversionBytes),
        offsetof(RgnMovementSequenceInput, checkBytes),
        offsetof(RgnMovementSequenceInput, maximumPhases),
        offsetof(RgnMovementSequenceInput, sequenceScratchBytes),
        offsetof(RgnMovementSequenceInput, sequenceBytes),
        offsetof(RgnMovementSequenceInput, samplingBytes),
        offsetof(RgnMovementSequenceInput, maximumPlanBytes),
        offsetof(RgnMovementSequenceInput, pose));
    printf("RgnMovementSequencePhase %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementSequencePhase),
           _Alignof(RgnMovementSequencePhase),
           offsetof(RgnMovementSequencePhase, model),
           offsetof(RgnMovementSequencePhase, endpoint),
           offsetof(RgnMovementSequencePhase, duration),
           offsetof(RgnMovementSequencePhase, query),
           offsetof(RgnMovementSequencePhase, target),
           offsetof(RgnMovementSequencePhase, reserved));
    printf("RgnMovementEndpointContext %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementEndpointContext),
           _Alignof(RgnMovementEndpointContext),
           offsetof(RgnMovementEndpointContext, start),
           offsetof(RgnMovementEndpointContext, goal),
           offsetof(RgnMovementEndpointContext, initial),
           offsetof(RgnMovementEndpointContext, body),
           offsetof(RgnMovementEndpointContext, phase),
           offsetof(RgnMovementEndpointContext, elapsed),
           offsetof(RgnMovementEndpointContext, duration));
    printf("RgnMovementEndpointResult %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementEndpointResult),
           _Alignof(RgnMovementEndpointResult),
           offsetof(RgnMovementEndpointResult, state),
           offsetof(RgnMovementEndpointResult, detail),
           offsetof(RgnMovementEndpointResult, refusal),
           offsetof(RgnMovementEndpointResult, hasState),
           offsetof(RgnMovementEndpointResult, reserved));
    printf("RgnMovementEndpointHost %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementEndpointHost),
           _Alignof(RgnMovementEndpointHost),
           offsetof(RgnMovementEndpointHost, user),
           offsetof(RgnMovementEndpointHost, revision),
           offsetof(RgnMovementEndpointHost, resolve));
    printf(
        "RgnMovementSequenceReport %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
        sizeof(RgnMovementSequenceReport),
        _Alignof(RgnMovementSequenceReport),
        offsetof(RgnMovementSequenceReport, request),
        offsetof(RgnMovementSequenceReport, source),
        offsetof(RgnMovementSequenceReport, queries),
        offsetof(RgnMovementSequenceReport, totalWork),
        offsetof(RgnMovementSequenceReport, work),
        offsetof(RgnMovementSequenceReport, preparedPhases),
        offsetof(RgnMovementSequenceReport, peakScratchBytes),
        offsetof(RgnMovementSequenceReport, residentBytes),
        offsetof(RgnMovementSequenceReport, peakRetainedBytes),
        offsetof(RgnMovementSequenceReport, controlBytes),
        offsetof(RgnMovementSequenceReport, conversionPeakBytes),
        offsetof(RgnMovementSequenceReport, planBytes),
        offsetof(RgnMovementSequenceReport, duration),
        offsetof(RgnMovementSequenceReport, cost),
        offsetof(RgnMovementSequenceReport, detail),
        offsetof(RgnMovementSequenceReport, refusal),
        offsetof(RgnMovementSequenceReport, hasSequence),
        offsetof(RgnMovementSequenceReport, hasQueries));
    printf("RgnMovementModelReport %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementModelReport),
           _Alignof(RgnMovementModelReport),
           offsetof(RgnMovementModelReport, model),
           offsetof(RgnMovementModelReport, work),
           offsetof(RgnMovementModelReport, conversionPeakBytes),
           offsetof(RgnMovementModelReport, handleBytes),
           offsetof(RgnMovementModelReport, detail),
           offsetof(RgnMovementModelReport, reserved));
    COMPOSITION_LAYOUT(RgnNavigationCaptureLimits, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationCompositionLimits, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationSearchSelection, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationRepairSelection, maximumChangedStates);
    COMPOSITION_LAYOUT(RgnNavigationSmoothingSelection, passCount);
    COMPOSITION_LAYOUT(RgnNavigationProfileComposition, search);
    COMPOSITION_LAYOUT(RgnNavigationCompositionReport, status);
    COMPOSITION_LAYOUT(RgnNavigationContextLimits, inputBytes);
    COMPOSITION_LAYOUT(RgnGroundGeometryInput, cells);
    COMPOSITION_LAYOUT(RgnNavigationContextReport, status);
    COMPOSITION_LAYOUT(RgnAgentWorldInput, user);
    COMPOSITION_LAYOUT(RgnAgentWorldBindings, snapshotPose);
    COMPOSITION_LAYOUT(RgnNavigationRecovery, maximumVelocityError);
    COMPOSITION_LAYOUT(RgnNavigationExecution, recovery);
    COMPOSITION_LAYOUT(RgnExecutionRecoveryReport, stopObserved);
    COMPOSITION_LAYOUT(RgnExecutionReport, recovery);
    COMPOSITION_LAYOUT(RgnNavigationStopInfo, retainedBytes);
    COMPOSITION_LAYOUT(RgnNavigationStopConnector, duration);
    COMPOSITION_LAYOUT(RgnNavigationStopSetupLimits, maximumKeyBytes);
    COMPOSITION_LAYOUT(RgnNavigationStopSetupReport, status);
    COMPOSITION_LAYOUT(RgnNavigationProfileAssembly, maximumFollowingBytes);
    COMPOSITION_LAYOUT(RgnGroundSamplingProvider, maximumConversionBytes);
    printf("RgnNavigationGroundDomain %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnNavigationGroundDomain),
           _Alignof(RgnNavigationGroundDomain),
           offsetof(RgnNavigationGroundDomain, geometry),
           offsetof(RgnNavigationGroundDomain, source),
           offsetof(RgnNavigationGroundDomain, sampling),
           offsetof(RgnNavigationGroundDomain, movements),
           offsetof(RgnNavigationGroundDomain, movementCount));
    printf("RgnNavigationVolumeDomain %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnNavigationVolumeDomain),
           _Alignof(RgnNavigationVolumeDomain),
           offsetof(RgnNavigationVolumeDomain, geometry),
           offsetof(RgnNavigationVolumeDomain, source),
           offsetof(RgnNavigationVolumeDomain, variants),
           offsetof(RgnNavigationVolumeDomain, variantCount),
           offsetof(RgnNavigationVolumeDomain, movements),
           offsetof(RgnNavigationVolumeDomain, movementCount),
           offsetof(RgnNavigationVolumeDomain, translation),
           offsetof(RgnNavigationVolumeDomain, frame));
    COMPOSITION_LAYOUT(RgnNavigationSourcePort, state);
    COMPOSITION_LAYOUT(RgnNavigationSourceTransfer, duration);
    COMPOSITION_LAYOUT(RgnNavigationSourceCompositionLimits, maximumScratchBytes);
    COMPOSITION_LAYOUT(RgnNavigationSourceComposition, limits);
    COMPOSITION_LAYOUT(RgnNavigationSourceCompositionReport, status);
    COMPOSITION_LAYOUT(RgnSessionSourcePortsReport, status);
    COMPOSITION_LAYOUT(RgnVelocityInterval, maximum);
    COMPOSITION_LAYOUT(RgnProfileGravityTransfer, terminalChange);
    COMPOSITION_LAYOUT(RgnPhase, extension);
    COMPOSITION_LAYOUT(RgnSmoothingPhase, begin);
    COMPOSITION_LAYOUT(RgnExecutionCommand, execution);
    COMPOSITION_LAYOUT(RgnExecutionProposalDetails, coordination);
    COMPOSITION_LAYOUT(RgnHostMovementRequest, duration);
    COMPOSITION_LAYOUT(RgnHostMovementPrediction, extension);
    COMPOSITION_LAYOUT(RgnHostMovementCandidate, priority);
    COMPOSITION_LAYOUT(RgnHostMovementSample, hasContact);
    COMPOSITION_LAYOUT(RgnHostMovementCubicReference, controls);
    printf("RgnHostMovementDefinition %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnHostMovementDefinition),
           _Alignof(RgnHostMovementDefinition),
           offsetof(RgnHostMovementDefinition, model),
           offsetof(RgnHostMovementDefinition, predict),
           offsetof(RgnHostMovementDefinition, evaluate),
           offsetof(RgnHostMovementDefinition, enclose),
           offsetof(RgnHostMovementDefinition, advance),
           offsetof(RgnHostMovementDefinition, user),
           offsetof(RgnHostMovementDefinition, passiveTranslation),
           offsetof(RgnHostMovementDefinition, reserved),
           offsetof(RgnHostMovementDefinition, cubic),
           offsetof(RgnHostMovementDefinition, retarget),
           offsetof(RgnHostMovementDefinition, borrowCallbacks),
           offsetof(RgnHostMovementDefinition, evaluateInWorld));
    COMPOSITION_LAYOUT(RgnProfileHostMovement, duration);
    COMPOSITION_LAYOUT(RgnProfileMovementExtensions, modelCount);
    COMPOSITION_LAYOUT(RgnMovementTransfer, terminalChange);
    COMPOSITION_LAYOUT(RgnMovementDescription, transfer);
    COMPOSITION_LAYOUT(RgnMovementDefinition, hosted);
    COMPOSITION_LAYOUT(RgnMovementCatalogueRow, generation);
    COMPOSITION_LAYOUT(RgnMovementCatalogueInput, work);
    COMPOSITION_LAYOUT(RgnMovementCatalogueReport, movementIssue);
    COMPOSITION_LAYOUT(RgnMovementCatalogueEntry, transfer);
    COMPOSITION_LAYOUT(RgnMovementProfileOverride, definition);
    COMPOSITION_LAYOUT(RgnMovementCatalogueUse, maximumSelectedDurations);
    COMPOSITION_LAYOUT(RgnDestinationTableInput, work);
    COMPOSITION_LAYOUT(RgnDestinationTableReport, problem);
    printf("RgnMovementNodeResult %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementNodeResult),
           _Alignof(RgnMovementNodeResult),
           offsetof(RgnMovementNodeResult, status),
           offsetof(RgnMovementNodeResult, hasState),
           offsetof(RgnMovementNodeResult, state));
    printf("RgnMovementTransition %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementTransition),
           _Alignof(RgnMovementTransition),
           offsetof(RgnMovementTransition, from),
           offsetof(RgnMovementTransition, target),
           offsetof(RgnMovementTransition, action),
           offsetof(RgnMovementTransition, model),
           offsetof(RgnMovementTransition, request));
    printf("RgnMovementLookup %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementLookup),
           _Alignof(RgnMovementLookup),
           offsetof(RgnMovementLookup, status),
           offsetof(RgnMovementLookup, hasTransition),
           offsetof(RgnMovementLookup, transition));
    printf("RgnMovementSourceCallbacks %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementSourceCallbacks),
           _Alignof(RgnMovementSourceCallbacks),
           offsetof(RgnMovementSourceCallbacks, user),
           offsetof(RgnMovementSourceCallbacks, revision),
           offsetof(RgnMovementSourceCallbacks, state),
           offsetof(RgnMovementSourceCallbacks, expand),
           offsetof(RgnMovementSourceCallbacks, describe),
           offsetof(RgnMovementSourceCallbacks, presence),
           offsetof(RgnMovementSourceCallbacks, incoming),
           offsetof(RgnMovementSourceCallbacks, exhaustion));
    printf("RgnPlanarControlSelection %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnPlanarControlSelection),
           _Alignof(RgnPlanarControlSelection),
           offsetof(RgnPlanarControlSelection, selection),
           offsetof(RgnPlanarControlSelection, axes),
           offsetof(RgnPlanarControlSelection, forward),
           offsetof(RgnPlanarControlSelection, right));
    printf("RgnRotationInput %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnRotationInput),
           _Alignof(RgnRotationInput),
           offsetof(RgnRotationInput, kind),
           offsetof(RgnRotationInput, x),
           offsetof(RgnRotationInput, y),
           offsetof(RgnRotationInput, z),
           offsetof(RgnRotationInput, scalar),
           offsetof(RgnRotationInput, vector));
    printf("RgnPlacementRotation %zu %zu %zu %zu %zu\n",
           sizeof(RgnPlacementRotation),
           _Alignof(RgnPlacementRotation),
           offsetof(RgnPlacementRotation, rotation),
           offsetof(RgnPlacementRotation, maximumPositionError),
           offsetof(RgnPlacementRotation, maximumVelocityError));
    printf("RgnGroundMeshBuildInput %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshBuildInput),
           _Alignof(RgnGroundMeshBuildInput),
           offsetof(RgnGroundMeshBuildInput, geometry),
           offsetof(RgnGroundMeshBuildInput, triangles),
           offsetof(RgnGroundMeshBuildInput, triangleCount),
           offsetof(RgnGroundMeshBuildInput, work),
           offsetof(RgnGroundMeshBuildInput, inputBytes),
           offsetof(RgnGroundMeshBuildInput, resident),
           offsetof(RgnGroundMeshBuildInput, topologyReuse),
           offsetof(RgnGroundMeshBuildInput, reserved));
    printf("RgnGroundMeshStatistics %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshStatistics),
           _Alignof(RgnGroundMeshStatistics),
           offsetof(RgnGroundMeshStatistics, work),
           offsetof(RgnGroundMeshStatistics, peakTemporaryBytes),
           offsetof(RgnGroundMeshStatistics, retainedBytes),
           offsetof(RgnGroundMeshStatistics, peakRetainedBytes),
           offsetof(RgnGroundMeshStatistics, controlBytes),
           offsetof(RgnGroundMeshStatistics, cellsX),
           offsetof(RgnGroundMeshStatistics, cellsZ),
           offsetof(RgnGroundMeshStatistics, heightVoxels),
           offsetof(RgnGroundMeshStatistics, radiusVoxels),
           offsetof(RgnGroundMeshStatistics, climbVoxels),
           offsetof(RgnGroundMeshStatistics, topologyReused));
    printf("RgnGroundMeshBuildReport %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshBuildReport),
           _Alignof(RgnGroundMeshBuildReport),
           offsetof(RgnGroundMeshBuildReport, status),
           offsetof(RgnGroundMeshBuildReport, detail),
           offsetof(RgnGroundMeshBuildReport, work),
           offsetof(RgnGroundMeshBuildReport, statistics),
           offsetof(RgnGroundMeshBuildReport, conversionBytes),
           offsetof(RgnGroundMeshBuildReport, transportControlBytes));
    printf("RgnGroundMeshSettings %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshSettings),
           _Alignof(RgnGroundMeshSettings),
           offsetof(RgnGroundMeshSettings, cellSize),
           offsetof(RgnGroundMeshSettings, cellHeight),
           offsetof(RgnGroundMeshSettings, bodyHeight),
           offsetof(RgnGroundMeshSettings, bodyRadius),
           offsetof(RgnGroundMeshSettings, climb),
           offsetof(RgnGroundMeshSettings, inputError),
           offsetof(RgnGroundMeshSettings, slopeDegrees),
           offsetof(RgnGroundMeshSettings, contourErrorCells),
           offsetof(RgnGroundMeshSettings, edgeLengthCells),
           offsetof(RgnGroundMeshSettings, minimumRegionCells),
           offsetof(RgnGroundMeshSettings, mergeRegionCells),
           offsetof(RgnGroundMeshSettings, verticesPerPolygon));
    printf("RgnGroundMeshInfo %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshInfo),
           _Alignof(RgnGroundMeshInfo),
           offsetof(RgnGroundMeshInfo, revision),
           offsetof(RgnGroundMeshInfo, origin),
           offsetof(RgnGroundMeshInfo, up),
           offsetof(RgnGroundMeshInfo, reserved),
           offsetof(RgnGroundMeshInfo, settings),
           offsetof(RgnGroundMeshInfo, statistics),
           offsetof(RgnGroundMeshInfo, vertices),
           offsetof(RgnGroundMeshInfo, polygons),
           offsetof(RgnGroundMeshInfo, corners));
    printf("RgnGroundPolygon %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundPolygon),
           _Alignof(RgnGroundPolygon),
           offsetof(RgnGroundPolygon, firstCorner),
           offsetof(RgnGroundPolygon, cornerCount),
           offsetof(RgnGroundPolygon, center));
    printf("RgnGroundCorner %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundCorner),
           _Alignof(RgnGroundCorner),
           offsetof(RgnGroundCorner, vertex),
           offsetof(RgnGroundCorner, neighbor),
           offsetof(RgnGroundCorner, hasNeighbor),
           offsetof(RgnGroundCorner, reserved));
    printf("RgnVolumeBuildInput %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeBuildInput),
           _Alignof(RgnVolumeBuildInput),
           offsetof(RgnVolumeBuildInput, revision),
           offsetof(RgnVolumeBuildInput, origin),
           offsetof(RgnVolumeBuildInput, localBounds),
           offsetof(RgnVolumeBuildInput, maximumDepth),
           offsetof(RgnVolumeBuildInput, reserved),
           offsetof(RgnVolumeBuildInput, temporaryBytes),
           offsetof(RgnVolumeBuildInput, retainedBytes),
           offsetof(RgnVolumeBuildInput, cells),
           offsetof(RgnVolumeBuildInput, work));
    printf(
        "RgnVolumeStatistics %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
        sizeof(RgnVolumeStatistics),
        _Alignof(RgnVolumeStatistics),
        offsetof(RgnVolumeStatistics, work),
        offsetof(RgnVolumeStatistics, classifications),
        offsetof(RgnVolumeStatistics, cells),
        offsetof(RgnVolumeStatistics, branches),
        offsetof(RgnVolumeStatistics, leaves),
        offsetof(RgnVolumeStatistics, freeLeaves),
        offsetof(RgnVolumeStatistics, blockedLeaves),
        offsetof(RgnVolumeStatistics, mixedLeaves),
        offsetof(RgnVolumeStatistics, unknownLeaves),
        offsetof(RgnVolumeStatistics, peakTemporaryBytes),
        offsetof(RgnVolumeStatistics, retainedBytes),
        offsetof(RgnVolumeStatistics, peakRetainedBytes),
        offsetof(RgnVolumeStatistics, controlBytes),
        offsetof(RgnVolumeStatistics, descriptorBytes),
        offsetof(RgnVolumeStatistics, deepestLeaf),
        offsetof(RgnVolumeStatistics, reserved));
    printf("RgnVolumeBuildReport %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeBuildReport),
           _Alignof(RgnVolumeBuildReport),
           offsetof(RgnVolumeBuildReport, status),
           offsetof(RgnVolumeBuildReport, detail),
           offsetof(RgnVolumeBuildReport, work),
           offsetof(RgnVolumeBuildReport, statistics),
           offsetof(RgnVolumeBuildReport, transportControlBytes));
    printf("RgnVolumeInfo %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeInfo),
           _Alignof(RgnVolumeInfo),
           offsetof(RgnVolumeInfo, revision),
           offsetof(RgnVolumeInfo, origin),
           offsetof(RgnVolumeInfo, localBounds),
           offsetof(RgnVolumeInfo, maximumDepth),
           offsetof(RgnVolumeInfo, fullyKnown),
           offsetof(RgnVolumeInfo, statistics),
           offsetof(RgnVolumeInfo, storageKind),
           offsetof(RgnVolumeInfo, reserved),
           offsetof(RgnVolumeInfo, declaredExternalBytes));
    printf("RgnVolumeCellRef %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeCellRef),
           _Alignof(RgnVolumeCellRef),
           offsetof(RgnVolumeCellRef, revision),
           offsetof(RgnVolumeCellRef, value),
           offsetof(RgnVolumeCellRef, reserved));
    printf("RgnVolumeCell %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeCell),
           _Alignof(RgnVolumeCell),
           offsetof(RgnVolumeCell, reference),
           offsetof(RgnVolumeCell, bounds),
           offsetof(RgnVolumeCell, region),
           offsetof(RgnVolumeCell, depth),
           offsetof(RgnVolumeCell, leaf),
           offsetof(RgnVolumeCell, reserved));
    printf("RgnVolumeQueryLimits %zu %zu %zu %zu\n",
           sizeof(RgnVolumeQueryLimits),
           _Alignof(RgnVolumeQueryLimits),
           offsetof(RgnVolumeQueryLimits, work),
           offsetof(RgnVolumeQueryLimits, scratchBytes));
    printf("RgnVolumeQueryReport %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeQueryReport),
           _Alignof(RgnVolumeQueryReport),
           offsetof(RgnVolumeQueryReport, revision),
           offsetof(RgnVolumeQueryReport, status),
           offsetof(RgnVolumeQueryReport, detail),
           offsetof(RgnVolumeQueryReport, work),
           offsetof(RgnVolumeQueryReport, peakTemporaryBytes),
           offsetof(RgnVolumeQueryReport, visitedCells),
           offsetof(RgnVolumeQueryReport, offeredCells),
           offsetof(RgnVolumeQueryReport, callbackStatus),
           offsetof(RgnVolumeQueryReport, reserved));
    printf("RgnVolumeCellResult %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeCellResult),
           _Alignof(RgnVolumeCellResult),
           offsetof(RgnVolumeCellResult, report),
           offsetof(RgnVolumeCellResult, cell),
           offsetof(RgnVolumeCellResult, hasCell),
           offsetof(RgnVolumeCellResult, reserved));
    printf("RgnVolumeRegionResult %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeRegionResult),
           _Alignof(RgnVolumeRegionResult),
           offsetof(RgnVolumeRegionResult, report),
           offsetof(RgnVolumeRegionResult, region),
           offsetof(RgnVolumeRegionResult, hasRegion));
    printf("RgnVolumeSourceLimits %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeSourceLimits),
           _Alignof(RgnVolumeSourceLimits),
           offsetof(RgnVolumeSourceLimits, bytes),
           offsetof(RgnVolumeSourceLimits, scratchBytes),
           offsetof(RgnVolumeSourceLimits, proposalsPerState));
    printf("RgnGroundMeshSource %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshSource),
           _Alignof(RgnGroundMeshSource),
           offsetof(RgnGroundMeshSource, kind),
           offsetof(RgnGroundMeshSource, reserved),
           offsetof(RgnGroundMeshSource, build),
           offsetof(RgnGroundMeshSource, triangles),
           offsetof(RgnGroundMeshSource, triangleCount),
           offsetof(RgnGroundMeshSource, resident));
    printf("RgnVolumeGeometryInput %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeGeometryInput),
           _Alignof(RgnVolumeGeometryInput),
           offsetof(RgnVolumeGeometryInput, revision),
           offsetof(RgnVolumeGeometryInput, origin),
           offsetof(RgnVolumeGeometryInput, localBounds),
           offsetof(RgnVolumeGeometryInput, maximumDepth),
           offsetof(RgnVolumeGeometryInput, reserved),
           offsetof(RgnVolumeGeometryInput, temporaryBytes),
           offsetof(RgnVolumeGeometryInput, retainedBytes),
           offsetof(RgnVolumeGeometryInput, cells));
    printf("RgnVolumeGeometrySource %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeGeometrySource),
           _Alignof(RgnVolumeGeometrySource),
           offsetof(RgnVolumeGeometrySource, kind),
           offsetof(RgnVolumeGeometrySource, reserved),
           offsetof(RgnVolumeGeometrySource, build),
           offsetof(RgnVolumeGeometrySource, classify),
           offsetof(RgnVolumeGeometrySource, user),
           offsetof(RgnVolumeGeometrySource, resident));
    printf(
        "RgnGroundMeshImportInput %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
        sizeof(RgnGroundMeshImportInput),
        _Alignof(RgnGroundMeshImportInput),
        offsetof(RgnGroundMeshImportInput, revision),
        offsetof(RgnGroundMeshImportInput, origin),
        offsetof(RgnGroundMeshImportInput, up),
        offsetof(RgnGroundMeshImportInput, reserved),
        offsetof(RgnGroundMeshImportInput, settings),
        offsetof(RgnGroundMeshImportInput, vertices),
        offsetof(RgnGroundMeshImportInput, polygons),
        offsetof(RgnGroundMeshImportInput, corners),
        offsetof(RgnGroundMeshImportInput, vertexCount),
        offsetof(RgnGroundMeshImportInput, polygonCount),
        offsetof(RgnGroundMeshImportInput, cornerCount),
        offsetof(RgnGroundMeshImportInput, work),
        offsetof(RgnGroundMeshImportInput, inputBytes),
        offsetof(RgnGroundMeshImportInput, retainedBytes),
        offsetof(RgnGroundMeshImportInput, maximumVertices),
        offsetof(RgnGroundMeshImportInput, maximumPolygons),
        offsetof(RgnGroundMeshImportInput, maximumCorners));
    printf("RgnGroundMeshImportReport %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnGroundMeshImportReport),
           _Alignof(RgnGroundMeshImportReport),
           offsetof(RgnGroundMeshImportReport, status),
           offsetof(RgnGroundMeshImportReport, detail),
           offsetof(RgnGroundMeshImportReport, issue),
           offsetof(RgnGroundMeshImportReport, hasElement),
           offsetof(RgnGroundMeshImportReport, element),
           offsetof(RgnGroundMeshImportReport, work),
           offsetof(RgnGroundMeshImportReport, retainedBytes),
           offsetof(RgnGroundMeshImportReport, peakRetainedBytes),
           offsetof(RgnGroundMeshImportReport, controlBytes),
           offsetof(RgnGroundMeshImportReport, conversionBytes),
           offsetof(RgnGroundMeshImportReport, transportControlBytes));
    printf("RgnVolumeHostResult %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeHostResult),
           _Alignof(RgnVolumeHostResult),
           offsetof(RgnVolumeHostResult, detail),
           offsetof(RgnVolumeHostResult, hasCell),
           offsetof(RgnVolumeHostResult, region),
           offsetof(RgnVolumeHostResult, reserved),
           offsetof(RgnVolumeHostResult, cell),
           offsetof(RgnVolumeHostResult, visitedCells));
    printf("RgnVolumeHostDefinition %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVolumeHostDefinition),
           _Alignof(RgnVolumeHostDefinition),
           offsetof(RgnVolumeHostDefinition, metadata),
           offsetof(RgnVolumeHostDefinition, maximumScratchBytes),
           offsetof(RgnVolumeHostDefinition, user),
           offsetof(RgnVolumeHostDefinition, revision),
           offsetof(RgnVolumeHostDefinition, locate),
           offsetof(RgnVolumeHostDefinition, cell),
           offsetof(RgnVolumeHostDefinition, classify),
           offsetof(RgnVolumeHostDefinition, visit));
#undef COMPOSITION_LAYOUT
    printf("RgnEngagementInfo %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnEngagementInfo),
           _Alignof(RgnEngagementInfo),
           offsetof(RgnEngagementInfo, observation),
           offsetof(RgnEngagementInfo, receiptSequence),
           offsetof(RgnEngagementInfo, remaining),
           offsetof(RgnEngagementInfo, retainedBytes));
    printf("RgnEngagementBoundsReport %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnEngagementBoundsReport),
           _Alignof(RgnEngagementBoundsReport),
           offsetof(RgnEngagementBoundsReport, bounds),
           offsetof(RgnEngagementBoundsReport, work),
           offsetof(RgnEngagementBoundsReport, peakBytes),
           offsetof(RgnEngagementBoundsReport, detail),
           offsetof(RgnEngagementBoundsReport, hasBounds));
    printf("RgnTrajectoryInfo %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnTrajectoryInfo),
           _Alignof(RgnTrajectoryInfo),
           offsetof(RgnTrajectoryInfo, source),
           offsetof(RgnTrajectoryInfo, model),
           offsetof(RgnTrajectoryInfo, body),
           offsetof(RgnTrajectoryInfo, duration));
    printf("RgnAnchorBoundary %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnAnchorBoundary),
           _Alignof(RgnAnchorBoundary),
           offsetof(RgnAnchorBoundary, center),
           offsetof(RgnAnchorBoundary, radius),
           offsetof(RgnAnchorBoundary, maximumSubdivision),
           offsetof(RgnAnchorBoundary, source));
    printf("RgnMovementCheck %zu %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnMovementCheck),
           _Alignof(RgnMovementCheck),
           offsetof(RgnMovementCheck, source),
           offsetof(RgnMovementCheck, detail),
           offsetof(RgnMovementCheck, refusal),
           offsetof(RgnMovementCheck, coverage),
           offsetof(RgnMovementCheck, hasCheck));
    printf("RgnVectorResult %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnVectorResult),
           _Alignof(RgnVectorResult),
           offsetof(RgnVectorResult, vector),
           offsetof(RgnVectorResult, scalar),
           offsetof(RgnVectorResult, hasValue),
           offsetof(RgnVectorResult, value));
    printf("RgnBoundsResult %zu %zu %zu %zu %zu %zu\n",
           sizeof(RgnBoundsResult),
           _Alignof(RgnBoundsResult),
           offsetof(RgnBoundsResult, bounds),
           offsetof(RgnBoundsResult, point),
           offsetof(RgnBoundsResult, hasValue),
           offsetof(RgnBoundsResult, value));
    return 0;
}
