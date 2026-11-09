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
    return 0;
}
