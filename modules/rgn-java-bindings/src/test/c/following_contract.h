// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <math.h>
#include <stdio.h>

static RgnFollowingSettings followingSettings(void) {
    static const char strategy[] = "rgn.seek";
    static const double weights[] = {1, .5, 0};
    return (RgnFollowingSettings){.strategy = {strategy, sizeof(strategy) - 1},
                                  .weights = weights,
                                  .lookAheadDistance = 1,
                                  .maximumPhaseCost = 64,
                                  .maximumSpeed = 3,
                                  .maximumAcceleration = 8,
                                  .slowingRadius = 1,
                                  .weightCount = 3,
                                  .maximumLookAheadPhases = 2,
                                  .maximumModels = 4,
                                  .maximumFixedJunctions = 8,
                                  .maximumCandidates = 3,
                                  .maximumKeyBytes = 32,
                                  .maximumScratchBytes = 65536,
                                  .maximumRecoveryPhases = 2,
                                  .maximumPolicyBytes = 65536,
                                  .maximumConfigurationBytes = 65536,
                                  .maximumSteeringTerms = 1};
}
static int followingCheck(int condition, const char* message) {
    if (!condition)
        fprintf(stderr, "%s\n", message);
    return condition;
}

static void
followingAdvanceAxis(double* position, double* velocity, double first, double last, double step) {
    *position += *velocity * step + (2 * first + last) * step * step / 6;
    *velocity += (first + last) * step / 2;
}

static int followingDriveWithRegistry(RgnPlan* plan,
                                      RgnObservation observation,
                                      RgnVec3 goal,
                                      int fenced,
                                      RgnStatus* blockAfterDeviation,
                                      const uint64_t* goalPose,
                                      const RgnSteeringRegistry* registry) {
    RgnFollowingGuide guide;
    if (!followingCheck(rgnFollowingGuide(plan, &guide) == rgnReady && guide.phaseCount >= 2,
                        "following needs a guide with an internal junction"))
        return 0;
    const uint64_t representative = 0, fence = 1;
    const RgnRevision execution = {65, 1};
    RgnFollowingAdmissionInput input = {.guide = guide.revision,
                                        .episode = guide.episode,
                                        .permissions = {66, 1},
                                        .policy = {67, 1},
                                        .execution = execution,
                                        .modelPhases = &representative,
                                        .modelCount = 1,
                                        .fixedJunctions = fenced ? &fence : NULL,
                                        .junctionCount = fenced ? 1 : 0,
                                        .work = 65536};
    RgnFollowingAdmissionReport admitted;
    if (!followingCheck(rgnFollowingAdmitWithRegistry(plan, &input, NULL, registry, &admitted)
                                == rgnMemoryLimit
                            && !admitted.admission.committed && admitted.work == 0,
                        "following permission bytes are checked before copying"))
        return 0;
    input.maximumPermissionBytes = 4096;
    ++input.guide.revision;
    if (!followingCheck(rgnFollowingAdmitWithRegistry(plan, &input, NULL, registry, &admitted)
                                == rgnStale
                            && !admitted.admission.committed,
                        "stale following permissions preserve the guide"))
        return 0;
    input.guide = guide.revision;
    if (!followingCheck(rgnFollowingAdmitWithRegistry(plan, &input, NULL, registry, &admitted)
                                == rgnReady
                            && admitted.admission.committed && admitted.admission.hasExecution
                            && admitted.hasPolicyReport && admitted.residentBytes
                            && admitted.guide.revision == guide.revision.revision,
                        "following admission installs the policy for the exact guide"))
        return 0;

    if (registry
        && !followingCheck(rgnSteeringRegistryDestroy((RgnSteeringRegistry*)registry)
                               == rgnAuthorityUnresolved,
                           "the admitted native policy retains its registry"))
        return 0;

    int deviated = 0, recovered = 0;
    uint64_t before = 0;
    const int mustStop = fenced || blockAfterDeviation;
    for (unsigned step = 0; step < 2048; ++step) {
        RgnExecutionReport report;
        RgnExecutionCommand command;
        if (rgnExecutionPropose(plan, &observation, .125, &command, &report) != rgnReady)
            return 0;
        if (!command.sequence) {
            if (!followingCheck(mustStop && deviated && report.interruptionRequested
                                    && report.authority == rgnAuthorityOwned,
                                "refused bridge retains authority pending stop"))
                return 0;
            if (rgnExecutionPropose(plan, &observation, .125, &command, &report) != rgnReady
                || command.kind != rgnCommandInterrupt || !command.sequence)
                return 0;
        }
        if (deviated && !recovered && command.kind != rgnCommandInterrupt) {
            if (!followingCheck(!mustStop && command.kind == rgnCommandTransition
                                    && command.execution.identity == execution.identity
                                    && command.phase.initial.velocity.z
                                           == observation.state.velocity.z
                                    && report.work > before,
                                "bridge uses the observed deviation under the same grant"))
                return 0;
            recovered = 1;
        }
        if (command.kind == rgnCommandBegin) {
            observation.owner = execution;
            observation.hasOwner = 1;
        } else if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples samples;
            if (rgnExecutionSample(plan, command.sequence, &observation.source, 32, &samples)
                != rgnReady)
                return 0;
            const double elapsed = command.end - command.begin;
            followingAdvanceAxis(&observation.state.position.x,
                                 &observation.state.velocity.x,
                                 samples.begin.acceleration.x,
                                 samples.end.acceleration.x,
                                 elapsed);
            followingAdvanceAxis(&observation.state.position.y,
                                 &observation.state.velocity.y,
                                 samples.begin.acceleration.y,
                                 samples.end.acceleration.y,
                                 elapsed);
            followingAdvanceAxis(&observation.state.position.z,
                                 &observation.state.velocity.z,
                                 samples.begin.acceleration.z,
                                 samples.end.acceleration.z,
                                 elapsed);
            observation.state.hostState = samples.end.hostState;
            observation.time += elapsed;
            if (command.phaseFinal && command.releasesAtPhaseEnd)
                observation.hasOwner = 0;
        } else if (command.kind == rgnCommandInterrupt) {
            observation.hasOwner = 0;
            observation.state.velocity = (RgnVec3){0, 0, 0};
        }
        ++observation.version;
        const RgnExecutionReceipt receipt = {.observation = observation,
                                             .execution = execution,
                                             .sequence = command.sequence,
                                             .disposition = rgnReceiptApplied,
                                             .hasObservation = 1};
        if (rgnExecutionAcknowledge(plan, &receipt, &report) != rgnReady)
            return 0;
        if (report.phase == rgnExecInterrupted)
            return followingCheck(mustStop && report.authority == rgnAuthorityFree,
                                  "observed interruption releases authority");
        if (report.phase == rgnExecCompleted)
            return followingCheck(
                !mustStop && (goalPose || recovered) && report.authority == rgnAuthorityFree
                    && (!goalPose || report.arrival.state.hostState == *goalPose)
                    && report.hasArrival && fabs(report.arrival.state.position.x - goal.x) < 1e-6
                    && fabs(report.arrival.state.position.y - goal.y) < 1e-6
                    && fabs(report.arrival.state.position.z - goal.z) < 1e-6,
                "observed arrival after following the guide");
        if (!goalPose && !deviated && command.phaseFinal && !command.releasesAtPhaseEnd) {
            observation.state.velocity.z += .01;
            ++observation.version;
            before = report.work;
            deviated = 1;
            if (blockAfterDeviation)
                *blockAfterDeviation = rgnCollision;
        }
    }
    return followingCheck(0, "following test exceeded its step bound");
}

static int followingDrive(RgnPlan* plan,
                          RgnObservation observation,
                          RgnVec3 goal,
                          int fenced,
                          RgnStatus* blockAfterDeviation,
                          const uint64_t* goalPose) {
    return followingDriveWithRegistry(
        plan, observation, goal, fenced, blockAfterDeviation, goalPose, NULL);
}
