// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <stddef.h>

static RgnStatus profileRootConfiguredImpl(uint32_t allowed,
                                           int repair,
                                           const RgnMovementRequestPolicy* policy,
                                           int selectBoth,
                                           const RgnNavigationOptions* navigation,
                                           const RgnProfileOrientation* orientation,
                                           const RgnNavigationProfileSections* configuration,
                                           RgnNavigationProfile** output,
                                           const RgnNavigationProfileComposition* composition,
                                           RgnNavigationCompositionReport* report,
                                           uint64_t workLimit,
                                           uint64_t inputLimit,
                                           const RgnNavigationSections* additions,
                                           const RgnNavigationProfileAssembly* extra) {
    const RgnNavigationProfileInput input = {.profile = {200, 1},
                                             .catalogue = {201, 1},
                                             .strategy = rgnAStar,
                                             .positionError = 1e-6,
                                             .velocityError = 1e-6,
                                             .timeError = 1e-6,
                                             .maximumStep = .125,
                                             .searchStates = 1024,
                                             .queueEntries = 2048,
                                             .searchBytes = 1 << 22,
                                             .pathBytes = 1 << 20,
                                             .checkBytes = 1 << 18,
                                             .sequencePhases = 64,
                                             .sequenceScratchBytes = 1 << 20,
                                             .sequenceBytes = 1 << 20,
                                             .samplingBytes = 1 << 18,
                                             .work = workLimit,
                                             .inputBytes = inputLimit,
                                             .movementEntries = 2,
                                             .movementKeyBytes = 32,
                                             .catalogueBytes = 8192,
                                             .selectionBytes = 8192};
    const RgnNamedProfileMove entry = {.entry = {.key = {"floor", 5},
                                                 .movement = {.model = {3, 1},
                                                              .speed = 12,
                                                              .acceleration = 32,
                                                              .range = 8,
                                                              .maximumDuration = 2,
                                                              .generationDistance = 8,
                                                              .duration = 2,
                                                              .costPerSecond = 1,
                                                              .metric = rgnSpatial,
                                                              .contact = rgnContinuousSupport,
                                                              .endpoints = rgnSupportRequired}}};
    const RgnNavigationRepairSettings incremental = {{202, 1}, rgnDStarLite, 0, 1 << 22, 1024};
    const RgnNavigationProfileOptions options = {.navigation = navigation,
                                                 .repair = repair ? &incremental : NULL,
                                                 .orientation = orientation,
                                                 .allowedRequestSections = allowed,
                                                 .configuration = configuration};
    uint64_t work;
    RgnNamedProfileMove catalogue[] = {entry, entry};
    catalogue[1].entry.key = (RgnSteeringKey){"other", 5};
    catalogue[1].entry.movement.model.identity = 4;
    catalogue[1].entry.movement.costPerSecond = 3;
    const RgnSteeringKey selected[] = {catalogue[0].entry.key, catalogue[1].entry.key};
    if (composition) {
        RgnNavigationProfileAssembly assembly = {
            .input = &input,
            .catalogue = catalogue,
            .catalogueCount = 2,
            .selection = selected,
            .selectionCount = selectBoth ? 2 : 1,
            .options = &options,
            .policy = policy,
            .composition = composition,
            .additions = additions,
            .maximumFollowingCandidates =
                additions && additions->following     ? additions->following->maximumCandidates
                : configuration                       ? configuration->maximumFollowingCandidates
                : navigation && navigation->following ? navigation->following->maximumCandidates
                                                      : 0,
            .maximumFollowingBytes = additions && additions->following
                                         ? additions->following->policyBytes
                                     : configuration ? configuration->maximumFollowingBytes
                                     : navigation && navigation->following
                                         ? navigation->following->maximumConfigurationBytes
                                         : 0};
        if (extra) {
            assembly.common = extra->common;
            assembly.commonChoice = extra->commonChoice;
            assembly.maximumFollowingCandidates = extra->maximumFollowingCandidates;
            assembly.maximumFollowingBytes = extra->maximumFollowingBytes;
        }
        return rgnNavigationProfileAssemble(&assembly, output, report);
    }
    return policy
               ? rgnNavigationProfileCreateWithMovementPolicy(&input,
                                                              catalogue,
                                                              2,
                                                              selected,
                                                              selectBoth ? 2 : 1,
                                                              &options,
                                                              policy,
                                                              output,
                                                              &work)
               : rgnNavigationProfileCreateConfigured(
                     &input, catalogue, 2, selected, selectBoth ? 2 : 1, &options, output, &work);
}

static RgnStatus profileRootConfigured(uint32_t allowed,
                                       int repair,
                                       const RgnMovementRequestPolicy* policy,
                                       int selectBoth,
                                       const RgnNavigationOptions* navigation,
                                       const RgnProfileOrientation* orientation,
                                       const RgnNavigationProfileSections* configuration,
                                       RgnNavigationProfile** output) {
    return profileRootConfiguredImpl(allowed,
                                     repair,
                                     policy,
                                     selectBoth,
                                     navigation,
                                     orientation,
                                     configuration,
                                     output,
                                     NULL,
                                     NULL,
                                     4096,
                                     4096,
                                     NULL,
                                     NULL);
}

static RgnStatus profileRootComposed(uint32_t allowed,
                                     int repair,
                                     const RgnNavigationProfileSections* configuration,
                                     const RgnNavigationProfileComposition* composition,
                                     RgnNavigationProfile** output,
                                     RgnNavigationCompositionReport* report,
                                     uint64_t work,
                                     uint64_t inputBytes) {
    return profileRootConfiguredImpl(allowed,
                                     repair,
                                     NULL,
                                     0,
                                     NULL,
                                     NULL,
                                     configuration,
                                     output,
                                     composition,
                                     report,
                                     work,
                                     inputBytes,
                                     NULL,
                                     NULL);
}

static RgnStatus profileRootComposedSections(uint32_t allowed,
                                             int repair,
                                             const RgnNavigationProfileSections* configuration,
                                             const RgnNavigationProfileComposition* composition,
                                             const RgnNavigationSections* additions,
                                             RgnNavigationProfile** output,
                                             RgnNavigationCompositionReport* report,
                                             uint64_t work,
                                             uint64_t inputBytes) {
    return profileRootConfiguredImpl(allowed,
                                     repair,
                                     NULL,
                                     0,
                                     NULL,
                                     NULL,
                                     configuration,
                                     output,
                                     composition,
                                     report,
                                     work,
                                     inputBytes,
                                     additions,
                                     NULL);
}

static RgnStatus profileRootOptions(uint32_t allowed,
                                    int repair,
                                    const RgnMovementRequestPolicy* policy,
                                    int selectBoth,
                                    const RgnNavigationOptions* navigation,
                                    const RgnProfileOrientation* orientation,
                                    RgnNavigationProfile** output) {
    return profileRootConfigured(
        allowed, repair, policy, selectBoth, navigation, orientation, NULL, output);
}

static RgnStatus profileRoot(uint32_t allowed,
                             int repair,
                             const RgnMovementRequestPolicy* policy,
                             int selectBoth,
                             RgnNavigationProfile** output) {
    return profileRootOptions(allowed, repair, policy, selectBoth, NULL, NULL, output);
}
