// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <stddef.h>
#include <stdio.h>

int main(void) {
    printf("%u %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu %zu\n",
           (unsigned)rgnAbiCurrent,
           sizeof(RgnNavigationProfileOptions),
           _Alignof(RgnNavigationProfileOptions),
           offsetof(RgnNavigationProfileOptions, configuration),
           sizeof(RgnNavigationSections),
           _Alignof(RgnNavigationSections),
           offsetof(RgnNavigationSections, steeringAvoidance),
           sizeof(RgnNavigationProfileSections),
           _Alignof(RgnNavigationProfileSections),
           offsetof(RgnNavigationProfileSections, maximumKeyBytes),
           offsetof(RgnNavigationProfileSections, maximumFollowingCandidates),
           offsetof(RgnNavigationProfileSections, maximumFollowingBytes));

#define COMPOSITION_LAYOUT(type, field)                                                            \
    printf("%s %zu %zu %zu\n", #type, sizeof(type), _Alignof(type), offsetof(type, field))
    COMPOSITION_LAYOUT(RgnNavigationCaptureLimits, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationCompositionLimits, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationSearchSelection, maximumBytes);
    COMPOSITION_LAYOUT(RgnNavigationRepairSelection, maximumChangedStates);
    COMPOSITION_LAYOUT(RgnNavigationSmoothingSelection, passCount);
    COMPOSITION_LAYOUT(RgnNavigationProfileComposition, search);
    COMPOSITION_LAYOUT(RgnNavigationCompositionReport, status);
    COMPOSITION_LAYOUT(RgnNavigationRecovery, maximumVelocityError);
    COMPOSITION_LAYOUT(RgnNavigationExecution, recovery);
    COMPOSITION_LAYOUT(RgnExecutionRecoveryReport, stopObserved);
    COMPOSITION_LAYOUT(RgnExecutionReport, recovery);
    COMPOSITION_LAYOUT(RgnNavigationProfileAssembly, maximumFollowingBytes);
    COMPOSITION_LAYOUT(RgnVelocityInterval, maximum);
    COMPOSITION_LAYOUT(RgnProfileGravityTransfer, terminalChange);
    COMPOSITION_LAYOUT(RgnPhase, extension);
    COMPOSITION_LAYOUT(RgnExecutionCommand, execution);
    COMPOSITION_LAYOUT(RgnProfileGravityTable, transferCount);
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
