// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.configuration;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnFollowingAvoidanceSettings;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationAvoidance;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnNavigationRepairOverride;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.internal.ffm.RgnNavigationChecks;
import rgn.internal.ffm.RgnNavigationExecution;
import rgn.internal.ffm.RgnNavigationFollowing;
import rgn.internal.ffm.RgnNavigationFollowingAxes;
import rgn.internal.ffm.RgnNavigationIncremental;
import rgn.internal.ffm.RgnNavigationProfileSections;
import rgn.internal.ffm.RgnNavigationSectionLimits;
import rgn.internal.ffm.RgnNavigationSections;
import rgn.internal.ffm.RgnNavigationSequence;
import rgn.internal.ffm.RgnNavigationSteering;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.transport.execution.RecoveryWire;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.search.SearchWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing.FacingTarget;
import rgn.motion.steering.Steering.Issue;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Limits;
import rgn.navigation.configuration.NavigationSections.Policy;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.profile.NavigationProfile.ConfigurationLimits;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;

public final class NavigationSectionsWire {
    private NavigationSectionsWire() {}
    public static int policy(Policy policy) {
        int bits = 0;
        for (var section : policy.allowed())
            bits |= section(section);
        return bits;
    }
    public static MemorySegment limits(Arena call, Limits input) {
        var output = RgnNavigationSectionLimits.allocate(call);
        RgnNavigationSectionLimits.movement(output).copyFrom(
            MovementRequestWire.limits(call, input.movement()));
        RgnNavigationSectionLimits.followingBytes(output, input.followingBytes());
        return output;
    }
    // Ten fixed descriptors plus P pass IDs, W weights and K UTF-16 key units:
    // O(P+W+K) encoding time and bounded arena payload. Permission/physics
    // resolution remains native; fixed outer request/report controls are separate.
    public static MemorySegment request(SteeringWire wire, NavigationSections input,
                                        long maximumFollowingCandidates) {
        var output = RgnNavigationSections.allocate(wire);
        input.strategy().ifPresent(value -> {
            var choice = wire.allocate(JAVA_INT);
            choice.set(JAVA_INT, 0, SearchWire.strategy(value));
            RgnNavigationSections.strategy(output, choice);
        });
        input.checks().ifPresent(value -> {
            var fields = RgnNavigationChecks.allocate(wire);
            RgnNavigationChecks.bytes(fields, value.bytes());
            RgnNavigationChecks.positionError(fields, value.positionError());
            RgnNavigationChecks.velocityError(fields, value.velocityError());
            RgnNavigationSections.checks(output, fields);
        });
        input.sequence().ifPresent(value -> {
            var fields = RgnNavigationSequence.allocate(wire);
            RgnNavigationSequence.phases(fields, value.phases());
            RgnNavigationSequence.scratchBytes(fields, value.scratchBytes());
            RgnNavigationSequence.bytes(fields, value.bytes());
            RgnNavigationSections.sequence(output, fields);
        });
        input.execution().ifPresent(value -> {
            var fields = RgnNavigationExecution.allocate(wire);
            RgnNavigationExecution.positionError(fields, value.positionError());
            RgnNavigationExecution.velocityError(fields, value.velocityError());
            RgnNavigationExecution.timeError(fields, value.timeError());
            RgnNavigationExecution.maximumStep(fields, value.maximumStep());
            RgnNavigationExecution.samplingBytes(fields, value.samplingBytes());
            value.recovery().ifPresent(policy -> {
                RgnNavigationExecution.hasRecovery(fields, 1);
                RecoveryWire.write(RgnNavigationExecution.recovery(fields), policy);
            });
            RgnNavigationSections.execution(output, fields);
        });
        input.incremental().ifPresent(value -> {
            var fields = RgnNavigationIncremental.allocate(wire);
            RgnNavigationIncremental.strategy(fields, SearchWire.strategy(value.strategy()));
            RgnNavigationIncremental.scratchBytes(fields, value.scratchBytes());
            RgnNavigationIncremental.changedStates(fields, value.changedStates());
            RgnNavigationSections.incremental(output, fields);
        });
        input.steering().ifPresent(v -> RgnNavigationSections.steering(output, steering(wire, v)));
        input.smoothing().ifPresent(
            v -> RgnNavigationSections.smoothing(output, SmoothingWire.write(wire, v)));
        input.following().ifPresent(v
                                    -> RgnNavigationSections.following(
                                        output, following(wire, v, maximumFollowingCandidates)));
        input.steeringAvoidance().ifPresent(
            v -> RgnNavigationSections.steeringAvoidance(output, avoidance(wire, v)));
        return output;
    }

    // K UTF-16 units take O(K) conversion and O(UTF-8(K)) temporary wire bytes.
    // The parent wire enforces the shared aggregate cap; native resolution owns
    // the separate per-layer key cap. Denied requests expose presence only:
    // C checks its external permission before reading the empty descriptor.
    public static MemorySegment searchKey(SteeringWire wire, NavigationSections input,
                                          long maximumWireBytes, boolean materialize) {
        if (input == null || input.strategyKey().isEmpty())
            return MemorySegment.NULL;
        var payload = new SearchWire.Payload(wire, maximumWireBytes - wire.used());
        try {
            var output = RgnSearchKey.allocate(payload);
            if (materialize)
                payload.key(output, input.strategyKey().orElseThrow(), Long.MAX_VALUE);
            return output;
        } catch (SearchException error) {
            throw new SteeringWire.Failure(error.status(), Issue.NONE);
        }
    }

    /** Same cumulative wire cap and presence-only denied encoding as searchKey. */
    public static MemorySegment repair(SteeringWire wire, NavigationSections input,
                                       long maximumWireBytes, boolean materialize) {
        if (input.repair().isEmpty()) return MemorySegment.NULL;
        var payload = new SearchWire.Payload(wire, maximumWireBytes - wire.used());
        try {
            var output = RgnNavigationRepairOverride.allocate(payload);
            if (materialize) {
                var value = input.repair().orElseThrow();
                payload.key(RgnNavigationRepairOverride.strategy(output), value.key(), Long.MAX_VALUE);
                RgnNavigationRepairOverride.maximumScratchBytes(output, value.scratchBytes());
                RgnNavigationRepairOverride.maximumChangedStates(output, value.changedStates());
            }
            return output;
        } catch (SearchException error) {
            throw new SteeringWire.Failure(error.status(), Issue.NONE);
        }
    }

    public static MemorySegment profile(SteeringWire wire, NavigationSections input,
                                        ConfigurationLimits limits) {
        if (input.repair().isPresent())
            throw new IllegalArgumentException("Request repair needs a request revision; use profile repair declarations");
        var output = RgnNavigationProfileSections.allocate(wire);
        RgnNavigationProfileSections.values(
            output, request(wire, input, limits.maximumFollowingCandidates()));
        RgnNavigationProfileSections.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnNavigationProfileSections.maximumFollowingCandidates(
            output, limits.maximumFollowingCandidates());
        RgnNavigationProfileSections.maximumFollowingBytes(output, limits.maximumFollowingBytes());
        return output;
    }

    public static MemorySegment steering(SteeringWire wire, SteeringSettings input) {
        var output = RgnNavigationSteering.allocate(wire);
        var value = input.settings();
        RgnNavigationSteering.maximumSpeed(output, value.maximumSpeed());
        RgnNavigationSteering.maximumAcceleration(output, value.maximumAcceleration());
        RgnNavigationSteering.arrivalRadius(output, value.arrivalRadius());
        RgnNavigationSteering.slowingRadius(output, value.slowingRadius());
        RgnNavigationSteering.maximumTerms(output, input.maximumTerms());
        RgnNavigationSteering.scratchBytes(output, input.scratchBytes());
        RgnNavigationSteering.fleeDistance(output, wire.optionalScalar(value.fleeDistance()));
        RgnNavigationSteering.tangentialSpeed(output, wire.optionalScalar(value.tangentialSpeed()));
        if (value.prediction() != null)
            RgnNavigationSteering.prediction(output, wire.predictionSettings(value.prediction()));
        if (value.range() != null) {
            var range = RgnSteeringRangeSettings.allocate(wire);
            RgnSteeringRangeSettings.minimumDistance(range, value.range().minimumDistance());
            RgnSteeringRangeSettings.preferredDistance(range, value.range().preferredDistance());
            RgnSteeringRangeSettings.maximumDistance(range, value.range().maximumDistance());
            RgnSteeringRangeSettings.responseTime(range, value.range().responseTime());
            RgnNavigationSteering.range(output, range);
        }
        if (value.facing() != null) {
            var facing = RgnSteeringFacingSettings.allocate(wire);
            RgnSteeringFacingSettings.responseTime(facing, value.facing().responseTime());
            RgnSteeringFacingSettings.maximumSpeed(facing, value.facing().maximumSpeed());
            RgnSteeringFacingSettings.maximumAcceleration(facing,
                                                          value.facing().maximumAcceleration());
            RgnNavigationSteering.facing(output, facing);
        }
        RgnNavigationSteering.planeResponseTime(
            output, wire.optionalScalar(input.composition().planeResponseTime()));
        RgnNavigationSteering.rendezvousResponseTime(
            output, wire.optionalScalar(input.composition().rendezvousResponseTime()));
        input.spring().ifPresent(
            spring -> RgnNavigationSteering.spring(output, wire.springSettings(spring)));
        return output;
    }
    private static MemorySegment avoidance(SteeringWire wire, Avoidance input) {
        var output = RgnNavigationAvoidance.allocate(wire);
        GeometryWire.write(RgnNavigationAvoidance.frame(output), input.frame());
        var settings = RgnNavigationAvoidance.settings(output);
        RgnFollowingAvoidanceSettings.trackingError(settings, input.settings().trackingError());
        RgnFollowingAvoidanceSettings.maximumNeighbors(settings,
                                                       input.settings().maximumNeighbors());
        RgnFollowingAvoidanceSettings.maximumSubdivision(settings,
                                                         input.settings().maximumSubdivision());
        return output;
    }
    private static MemorySegment following(SteeringWire wire, Following input,
                                           long maximumFollowingCandidates) {
        int count = input.weights().size();
        if (count > maximumFollowingCandidates || count > input.maximumCandidates())
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
        var output = RgnNavigationFollowing.allocate(wire);
        wire.writeKey(RgnNavigationFollowing.strategy(output), input.strategy().orElse(null),
                      false);
        if (count != 0) {
            var weights = wire.allocate(JAVA_DOUBLE, count);
            for (int i = 0; i < count; ++i)
                weights.setAtIndex(JAVA_DOUBLE, i, input.weights().get(i));
            RgnNavigationFollowing.weights(output, weights);
        }
        RgnNavigationFollowing.weightCount(output, count);
        RgnNavigationFollowing.lookAheadDistance(output, input.lookAheadDistance());
        RgnNavigationFollowing.maximumPhaseCost(output, input.maximumPhaseCost());
        RgnNavigationFollowing.maximumLookAheadPhases(output, input.maximumLookAheadPhases());
        RgnNavigationFollowing.maximumModels(output, input.maximumModels());
        RgnNavigationFollowing.maximumFixedJunctions(output, input.maximumFixedJunctions());
        RgnNavigationFollowing.maximumCandidates(output, input.maximumCandidates());
        RgnNavigationFollowing.maximumKeyBytes(output, input.maximumKeyBytes());
        RgnNavigationFollowing.scratchBytes(output, input.scratchBytes());
        RgnNavigationFollowing.policyBytes(output, input.policyBytes());
        RgnNavigationFollowing.maximumRecoveryPhases(output, input.maximumRecoveryPhases());
        input.axes().ifPresent(value -> {
            if (value.frame().isPresent())
                throw new SteeringWire.Failure(Status.UNSUPPORTED, Issue.NONE);
            var axes = RgnNavigationFollowingAxes.allocate(wire);
            wire.writeKey(RgnNavigationFollowingAxes.radial(axes), value.radial().orElse(null),
                          false);
            wire.writeKey(RgnNavigationFollowingAxes.tangential(axes),
                          value.tangential().orElse(null), false);
            wire.writeKey(RgnNavigationFollowingAxes.facing(axes), value.facing(), true);
            RgnNavigationFollowingAxes.facingTarget(axes,
                                                    value.facingTarget() == FacingTarget.INDEPENDENT
                                                        ? RgnNative.rgnFollowingFaceIndependent()
                                                        : RgnNative.rgnFollowingFaceTranslation());
            value.tangentNormal().ifPresent(
                v -> RgnNavigationFollowingAxes.tangentNormal(axes, wire.vector(v)));
            value.facingNormal().ifPresent(
                v -> RgnNavigationFollowingAxes.facingNormal(axes, wire.vector(v)));
            value.reversalAxis().ifPresent(
                v -> RgnNavigationFollowingAxes.reversalAxis(axes, wire.vector(v)));
            RgnNavigationFollowing.axes(output, axes);
        });
        input.avoidance().ifPresent(
            value -> RgnNavigationFollowing.avoidance(output, avoidance(wire, value)));
        return output;
    }
    static int section(Section value) {
        return switch (value) {
            case STRATEGY -> RgnNative.rgnProfileRequestStrategy();
            case SEARCH -> RgnNative.rgnProfileRequestSearch();
            case CHECKS -> RgnNative.rgnProfileRequestChecks();
            case SEQUENCE -> RgnNative.rgnProfileRequestSequence();
            case EXECUTION -> RgnNative.rgnProfileRequestExecution();
            case PATH -> RgnNative.rgnProfileRequestPath();
            case INCREMENTAL -> RgnNative.rgnProfileRequestIncremental();
            case STEERING -> RgnNative.rgnProfileRequestSteering();
            case SMOOTHING -> RgnNative.rgnProfileRequestSmoothing();
            case FOLLOWING -> RgnNative.rgnProfileRequestFollowing();
            case STEERING_AVOIDANCE -> RgnNative.rgnProfileRequestSteeringAvoidance();
            case STEERING_CHOICE -> RgnNative.rgnProfileRequestSteeringRecipe();
        };
    }
}
