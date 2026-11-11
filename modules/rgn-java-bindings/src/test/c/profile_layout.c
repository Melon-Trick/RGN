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
    COMPOSITION_LAYOUT(RgnNavigationGroundDomain, movementCount);
    COMPOSITION_LAYOUT(RgnNavigationVolumeDomain, user);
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
    COMPOSITION_LAYOUT(RgnHostMovementDefinition, retarget);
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
#undef COMPOSITION_LAYOUT
    return 0;
}
